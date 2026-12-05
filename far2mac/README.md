# farflipper on macOS (far2mac)

farflipper is a FAR Manager 3 plugin. On macOS it runs in
[far2mac](https://github.com/crom83/far2mac) through far2m-mac's
`far3compat` adapter. The Windows sources are used as they are; the
macOS-only bits are under `#ifndef _WIN32` and in this folder.

## Build

You need the Xcode command line tools and [Homebrew](https://brew.sh):

```sh
brew install cmake pkg-config protobuf
git clone https://github.com/crom83/farflipper.git
cd farflipper
cmake -S far2mac -B build
cmake --build build -j
```

CMake fetches far2m-mac's sources (only the adapter and a small utility
library are built, not far2m itself) and puts the plugin into
`~/Library/Application Support/far2mac/Plugins/farflipper/`, the personal
plugins folder far2mac looks in. Restart far2mac: Flipper Zero appears in the
F11 plugins menu and in the drive menu.

Options:

- `-DFAR2M_SOURCE_DIR=<path>`: use a far2m-mac checkout you already have
  instead of fetching one.
- `-DFAR2M_GIT_TAG=<branch or tag>`: which far2mac to fetch (default: master).
- `-DFAR2MAC_USER_PLUGINS_DIR=<dir>`: put the plugin somewhere else.

When you build far2m-mac itself, it can build the plugin too:

```sh
cmake -S far2m-mac -B build -DFAR3_PLUGINS=/path/to/farflipper
cmake --build build --target farflipper
```

## Notes

- The Flipper is the serial device `/dev/cu.usbmodemflip_*`. The plugin
  finds it on its own, like a COM port on Windows. Close qFlipper or any
  other program that holds the port first.
- The protobuf messages are generated at build time from `proto/` (see
  `proto/SOURCE` for the upstream revision).
- `F3C_SERIAL_TRACE=1` in far2mac's environment dumps the serial traffic to
  stderr.
