# 蓝色星原 黑屏修复补丁

C proxy for the Qt platform plugin `qwindows.dll`.

Build (Linux/macOS -> Windows, zig cc):

```bash
cmake -S . -B build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=cmake/zig-toolchain.cmake \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Output:

```text
build/qwindows.dll
```

Install:

1. Backup the game's `qwindows.dll` as `qwindows_orig.bin`.
2. Copy `build/qwindows.dll` to the same directory.

The proxy forwards `qt_plugin_instance` and `qt_plugin_query_metadata` to
`qwindows_orig.bin` and runs the same window fix as `popup-fix-watch`: every
second it finds visible `Qt5152QWindowToolSaveBits` children of the
`UnityWndClass` / `AzurPromilia` window, then reparents, shows, resizes, and
repaints them. Unlike `popup-fix-watch`, it does not stop after 600 seconds.
