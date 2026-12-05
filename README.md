# FARFlipper

A [FAR Manager](https://www.farmanager.com/) plugin for
[Flipper Zero](https://flipperzero.one/): browse the Flipper's storage
(internal memory and SD card) in a panel over USB, copy files both ways,
create, rename and delete files and folders.

It talks to the Flipper over its USB serial port with the Flipper RPC
protocol (protobuf). Close qFlipper first: the port can only be used by one
program at a time.

## Windows (FAR Manager 3)

Open `farflipper.sln` in Visual Studio. protobuf comes from vcpkg
(`vcpkg.json`, static, with zlib).

## macOS (far2mac)

The same sources run in [far2mac](https://github.com/crom83/far2mac), FAR
Manager for macOS, through its `far3compat` adapter for FAR3 plugins:

```sh
brew install cmake pkg-config protobuf
git clone https://github.com/crom83/farflipper.git && cd farflipper
cmake -S far2mac -B build && cmake --build build -j
```

See [far2mac/README.md](far2mac/README.md) for details.

## License

GNU GPLv2, see [LICENSE.txt](LICENSE.txt). Third-party files keep their
own licenses: the WTL headers in `includes/` (MS-PL), the FAR Manager SDK
in `includes/FARUnicode` (BSD 3-clause) and the Flipper protobuf
definitions from
[flipperzero-protobuf](https://github.com/flipperdevices/flipperzero-protobuf).
