# Multi File Renamer

## Build a Windows installer

Install Qt 6, a C++ compiler, and Inno Setup 6 or 7. Configure CMake with your Qt installation, then build the `installer` target in Release mode:

```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/msvc2022_64"
cmake --build build --config Release --target installer
```

The setup executable is written to `build/installer/output/Release/`. The target stages the application and its Qt dependencies with `windeployqt`, then compiles `installer/MultiFileRenamer.iss` with ISCC. For MSVC builds it also includes the Visual C++ redistributable. If the tools are in nonstandard locations, set `WINDEPLOYQT_EXECUTABLE` and `INNO_SETUP_COMPILER` during CMake configuration.

For a single-configuration generator such as Ninja, configure a Release build directory (`-DCMAKE_BUILD_TYPE=Release`) to make a distributable installer. A Debug build produces a Debug installer for local testing and stages debug runtime DLLs rather than `vc_redist.x64.exe`.

Update the version in `CMakeLists.txt` before making a release.
