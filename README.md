# Memic

Command-line tool playing random sounds at random delays in realtime.

Each loop waits a random delay, then picks a random sound file and plays it with a random stereo pan and pitch. Playback uses [miniaudio](https://miniaud.io) through the default output device, so volume is controlled via the OS audio mixer (e.g. Windows volume mixer).

Supported sound formats: MP3, WAV, OGG, FLAC.

## Prerequisites

- [CMake](https://cmake.org) >= 3.15
- A C++23 compiler (e.g. MSVC, GCC 13+, Clang 16+)

## Build

```bash
cmake -B build
cmake --build build --config Release
```

The executable is produced as `memic` (`memic.exe` on Windows) inside the build directory, e.g. `build/Release/memic` or `build/Debug/memic.exe` depending on the selected configuration and generator.

## Usage

```bash
memic [options]
```

All regular files directly inside the input directory are used as clips. Subdirectories are ignored. If no file is found, the program exits with an error. Press `Ctrl+C` to stop the loop.

## Options

| Flag              | Default                | Description                                                  |
|-------------------|------------------------|--------------------------------------------------------------|
| `seed`            | Current Unix timestamp | Random seed for reproducibility                              |
| `sounds`          | `sounds`               | Directory containing sound files                             |
| `scripts`         | `scripts`              | Directory containing script files                            |
| `delay[lo]`       | `60`                   | Minimum delay between sounds, in seconds                     |
| `delay[hi]`       | `120`                  | Maximum delay between sounds, in seconds                     |
| `timeout`         | `30`                   | Grace period after a clip's source ends, in seconds          |

## Lua scripting

Playback is driven by a Lua script loaded from a specified folder (`scripts` by default). It is loaded once per clip, before playback starts. If the file is missing or fails to load, no sound is played for that clip.

All standard Lua libraries are available. At load time, the script has access to a `sound` object:

| Method                          | Description                                                               |
|---------------------------------|---------------------------------------------------------------------------|
| `sound:set_pan(value)`          | Stereo pan (`-1` = left, `1` = right).                                    |
| `sound:set_pitch(value)`        | Playback rate (`< 1` = slower/deeper, `> 1` = faster/higher).             |
| `sound:set_volume(value)`       | Volume multiplier (`1` = 100%).                                           |
| `sound:add_delay(delay, decay)` | Adds an echo node. `delay` is in seconds, `decay` is the feedback amount. |

Optional global callbacks are looked up when the script loads:

| Callback   | When it runs                                                  | Arguments                                          |
|------------|---------------------------------------------------------------|----------------------------------------------------|
| `OnBegin`  | Once, immediately after playback begins                       | `length` (total source length in PCM frames)       |
| `OnUpdate` | Roughly every 20 ms while the source is playing               | `progress` (0..1), `cursor`, `length` (PCM frames) |
| `OnEnd`    | Once, when the source ends, before the `timeout` grace period | `length` (total source length in PCM frames)       |

Callbacks are captured when the script loads, so redefining them later has no effect. `OnUpdate` is not called during the grace period after the source ends (see `timeout`), but delay/echo tails keep ringing until that period elapses.

Example `script.lua`:

```lua
sound:set_pan(math.random() * 2 - 1)
sound:set_pitch(0.8 + math.random() * 0.4)
sound:add_delay(0.25, 0.4)

function OnBegin(length)
    sound:set_volume(0)
end

function OnUpdate(progress, cursor, length)
    sound:set_volume(progress)
end

function OnEnd(length)
    sound:set_volume(1)
end
```

## Examples

```bash
# Run with default settings
memic

# Use a fixed seed for reproducible output
memic -seed 42

# Specify a custom sound directory and delay range
memic -sounds ./my-sounds -delay[lo]=30 -delay[hi]=60
```

## License

Copyright (c) Alexandre Breteau

This software is released under the terms of the MIT License.
See the [LICENSE](LICENSE) file for further information.
