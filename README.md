## Build & Run

Requires CMake, Ninja, a C++ compiler and vcpkg


---

### Linux

```sh
export VCPKG_ROOT=/path/to/vcpkg

cmake --build --preset linux-gcc-release

./out/build/linux-gcc-release/RPGgame
```

### Windows

```sh
$env:VCPKG_ROOT = "C:\path\to\vcpkg"

cmake --build --preset x64-release

.\out\build\x64-release\RPGgame.exe
```

### MacOS

```sh
export VCPKG_ROOT=/path/to/vcpkg

cmake --build --preset macos-release

./out/build/macos-release/RPGgame
```


