# ASTRA

[Download ASTRA Setup for Windows x64](https://github.com/aryamanm77/Astra/releases/latest/download/ASTRA-Setup.exe)

ASTRA is a native C17 traffic simulation. Start with eight cars at one junction. Watch the lights take turns, then explain how the same eight cars can make nine crossings.

![Eight cars at junction 12](docs/screenshots/overview.png)

## Your first demonstration

1. Run **ASTRA-Setup.exe** and open ASTRA. The installer includes the app, visual assets, learning materials and a separate academic terminal program. No ZIP is needed.
2. Press **Space** to pause. Pick a lane and predict which car will move first. Press **Space** again.
3. Watch **Cars in the demo**, **Stopped now** and **Crossings**. The same car can cross again.
4. Open **Traffic** to try four, eight or twelve cars. Compare **Adaptive lights** with **Fixed timer**. **Trends** shows the stopped count over time.
5. Press **G** for ten guided lessons or **P** for six presentation topics. **More** opens Cars, Route, DSA, Save and Log.

See the [beginner guide](BEGINNER_GUIDE.md), [one-minute script](DEMONSTRATION_SCRIPT.md), [project explanation](PROJECT_EXPLAINED.md), [flowchart](SYSTEM_FLOWCHART.pdf) and [quick reference](PROJECT_QUICK_REFERENCE.pdf).

The 3D app requires desktop OpenGL 2.1 and a minimum 1100 by 680 window. The Windows installer is self-signed, so Windows may show a publisher warning. The older academic scenarios, report, slides and their screenshots document the full-city project. They remain available for separate study. The desktop app loads traffic-only sessions.

## Project guide

- [Controls and troubleshooting](docs/manual.md)
- [Data structures, algorithms, state and file formats](docs/engineering.md)
- [Original academic project evaluation](docs/evaluation.md)
- [Verification status and open issues](docs/progress.md)
- [Report](reports/ASTRA-report.pdf), [editable report](reports/ASTRA-report.docx) and [PowerPoint](reports/ASTRA.pptx)
- [Release tests](benchmarks/tests.txt), [sanitizer tests](benchmarks/sanitizer.txt), [graphics](benchmarks/graphics.txt) and [terminal output](benchmarks/academic.txt)
- [Current rendering measurements](docs/rendering.md) and [earlier packaging checks](benchmarks/package-check.txt)

## Rebuild

Use CMake 3.20 or later and a C17 compiler. On Windows, install Visual Studio 2022 with the Desktop development with C++ workload for the MSVC C compiler and a Windows SDK. Application sources are C. The vendored Raylib CMake project also probes for a C++ compiler. No dependency download is required.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel 3
ctest --test-dir build -C Release --output-on-failure
.\build\bin\Release\academic.exe --demo
.\build\bin\Release\ASTRA.exe
```

Start development builds from the repository root to resolve local files. For a clean terminal-only configuration on Linux or Windows, use a separate folder.

```sh
cmake -S . -B headless -DCITY=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build headless
ctest --test-dir headless --output-on-failure
```

On Linux, the optional graphical build needs Raylib's X11 and OpenGL development dependencies. The Linux build has not been exercised here. Use `-DSANITIZE=ON -DCITY=OFF` in a fresh build to enable ASan with MSVC or ASan and UBSan with GCC/Clang. Windows needs the corresponding architecture's sanitizer libraries and the runtime DLL in PATH. See [asset notices](assets/NOTICE.md).
