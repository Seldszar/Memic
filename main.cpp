#define MINIAUDIO_IMPLEMENTATION
#define NOMINMAX

#include <expected>
#include <filesystem>
#include <future>
#include <print>
#include <random>
#include <ranges>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include <miniaudio.h>
#include <sol/sol.hpp>

using namespace std::chrono_literals;

static ma_engine g_engine;
static ma_sound g_sound;

struct Args {
	std::unordered_map<std::string, std::string> m;

	Args(int argc, char** argv) {
		for (int i = 1; i < argc; ++i) {
			std::string_view a = argv[i];

			if (!a.starts_with("-"))
				continue;

			a.remove_prefix(a.starts_with("--") ? 2 : 1);

			std::string_view v = "true";

			if (auto p = a.find('='); p != std::string_view::npos) {
				v = a.substr(p + 1); a = a.substr(0, p);
			}
			else if (i + 1 < argc && !std::string_view(argv[i + 1]).starts_with("-")) {
				v = argv[++i];
			}

			m[std::string(a)] = v;
		}
	}

	template <typename T> T get(std::string key, T implicit = {}) const {
		auto it = m.find(key);

		if (it == m.end())
			return implicit;

		const auto& s = it->second;

		if constexpr (std::same_as<T, std::string>)
			return s;

		if constexpr (std::same_as<T, bool>)
			return s == "true" || s == "1";

		if constexpr (std::integral<T>) {
			T r{}; std::from_chars(s.data(), s.data() + s.size(), r); return r;
		}

		if constexpr (std::floating_point<T>)
			return static_cast<T>(std::stod(s));

		return implicit;
	}
};

struct Context {
	ma_sound *sound;

	ma_uint32 channels;
	ma_uint32 sampleRate;

	std::vector<std::unique_ptr<ma_delay_node>>* delayNodes;

	void set_pan(float value) const {
		ma_sound_set_pan(sound, value);
	}

	void set_pitch(float value) const {
		ma_sound_set_pitch(sound, value);
	}

	void set_volume(float value) const {
		ma_sound_set_volume(sound, value);
	}

	void add_delay(float delay, float decay) {
		auto delayConfig = ma_delay_node_config_init(channels, sampleRate, delay * sampleRate, decay);
		auto delayNode = std::make_unique<ma_delay_node>();

		if (ma_delay_node_init(ma_engine_get_node_graph(&g_engine), &delayConfig, nullptr, delayNode.get()))
			std::println(stderr, "Failed to initialize delay node");

		ma_node_attach_output_bus(&sound, 0, delayNode.get(), 0);
		ma_node_attach_output_bus(delayNode.get(), 0, ma_engine_get_endpoint(&g_engine), 0);

		delayNodes->push_back(std::move(delayNode));
	}
};

static std::vector<std::filesystem::path> filter_by_extension(const std::filesystem::path& root, std::initializer_list<std::string_view> exts) {
	if (!std::filesystem::is_directory(root))
		return {};

	return std::filesystem::recursive_directory_iterator(root)
		| std::views::filter([](const auto& e) { return e.is_regular_file(); })
		| std::views::filter([exts](const auto& e) { return std::ranges::contains(exts, e.path().extension().string()); })
		| std::views::transform([](const auto& e) { return e.path(); })
		| std::ranges::to<std::vector<std::filesystem::path>>();
}

static std::expected<void, std::string> play_clip(std::filesystem::path sound_path, std::optional<std::filesystem::path> script_path, int timeout) {
	ma_sound sound;

	ma_uint64 cursor;
	ma_uint64 length;

	auto delayNodes = std::vector<std::unique_ptr<ma_delay_node>>();

	if (ma_sound_init_from_file(&g_engine, sound_path.string().c_str(), 0, nullptr, nullptr, &sound))
		return std::unexpected("Failed to initialize");

	if (ma_sound_get_length_in_pcm_frames(&sound, &length))
		return std::unexpected("Failed to get length");

	auto channels = ma_engine_get_channels(&g_engine);
	auto sampleRate = ma_engine_get_sample_rate(&g_engine);

	sol::state lua;

	Context context{
		&sound, channels, sampleRate, &delayNodes,
	};

	lua.open_libraries();

	lua.set("sound", context);
	lua.new_usertype<Context>("Context", "set_pan", &Context::set_pan, "set_pitch", &Context::set_pitch, "set_volume", &Context::set_volume, "add_delay", &Context::add_delay);

	auto result = script_path.has_value()
		? lua.do_file(script_path.value().string())
		: lua.do_string("");

	if (result.valid()) {
		sol::function onBegin = lua["OnBegin"];
		sol::function onUpdate = lua["OnUpdate"];
		sol::function onEnd = lua["OnEnd"];

		ma_sound_start(&sound);

		if (onBegin.valid())
			onBegin.call(length);

		while (ma_sound_is_playing(&sound)) {
			ma_sound_get_cursor_in_pcm_frames(&sound, &cursor);

			if (onUpdate.valid())
				onUpdate.call(length > 0 ? static_cast<double>(cursor) / length : 0., cursor, length);

			std::this_thread::sleep_for(20ms);
		}

		if (onEnd.valid())
			onEnd.call(length);

		std::this_thread::sleep_for(std::chrono::seconds(timeout));
	}

	for (auto& node : delayNodes)
		ma_delay_node_uninit(node.get(), nullptr);

	ma_sound_uninit(&sound);

	return {};
}

int main(int argc, char** argv) {
	Args args(argc, argv);

	std::println(R"(8b   d8                 w     )");
	std::println(R"(8YbmdP8 .d88b 8d8b.d8b. w .d8b)");
	std::println(R"(8  "  8 8.dP' 8P Y8P Y8 8 8   )");
	std::println(R"(8     8 `Y88P 8   8   8 8 `Y8P)");
	std::println();

	auto random_seed = args.get("seed", time(nullptr));

	auto sounds_path = args.get("sounds", "sounds");
	auto scripts_path = args.get("scripts", "scripts");

	auto delay_lo = args.get("delay[lo]", 300);
	auto delay_hi = args.get("delay[hi]", 600);

	auto timeout = args.get("timeout", 30);

	std::println("Sounds Path: \"{}\"", sounds_path);
	std::println("Scripts Path: \"{}\"", scripts_path);
	std::println("Random Seed: {}", random_seed);
	std::println("Delay Range: between {} and {} second(s)", delay_lo, delay_hi);
	std::println("Timeout: {} second(s)", timeout);
	std::println();

	if (ma_engine_init(nullptr, &g_engine)) {
		std::println(stderr, "Failed to initialize audio engine");
		return 1;
	}

	auto sound_paths = filter_by_extension(sounds_path, { ".flac", ".mp3", ".wav" });
	auto script_paths = filter_by_extension(scripts_path, { ".lua" });

	std::println("{} sound(s) found", sound_paths.size());
	std::println("{} script(s) found", script_paths.size());
	std::println();

	if (sound_paths.empty()) {
		std::println(stderr, "No sounds found. Exiting...");
		return 1;
	}

	std::println();
	std::println("Starting loop...");
	std::println();

	std::mt19937 rng(random_seed);

	std::uniform_int_distribution random_delay(delay_lo, delay_hi);
	std::uniform_int_distribution<size_t> random_sound(0, sound_paths.size() - 1);
	std::uniform_int_distribution<size_t> random_script(0, script_paths.size() - 1);

	std::vector<std::future<void>> live_clips;

	while (true) {
		std::this_thread::sleep_for(std::chrono::seconds(random_delay(rng)));

		std::erase_if(live_clips, [](auto& f) {
			return f.wait_for(0s) == std::future_status::ready;
		});

		std::filesystem::path sound_path;
		std::optional<std::filesystem::path> script_path;

		if (sound_paths.size() > 0)
			sound_path = sound_paths.at(random_sound(rng));

		if (script_paths.size() > 0)
			script_path = script_paths.at(random_script(rng));

		live_clips.push_back(std::async(std::launch::async, [sound_path, script_path, timeout] {
			std::println("Playing clip \"{}\" with \"{}\"...", sound_path.string(), script_path.value_or("<default>").string());

			if (auto r = play_clip(sound_path, script_path, timeout); !r)
				std::println(stderr, "Error while playing sound: {}", r.error());
		}));
	}

	ma_engine_uninit(&g_engine);

	return 0;
}
