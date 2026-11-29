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
