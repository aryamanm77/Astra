# ASTRA
**Advanced Smart Traffic and Response Architecture**  
One City. Infinite Intelligence.

ASTRA models one fictional district in native C17. A directed road graph connects 25 junctions, two hospitals, emergency bases, bus stops and shelters. Every count comes from the local model. This is an educational demonstration. Do not use it to make real traffic, medical or emergency decisions.

![Meridian District during a simulated morning rush](docs/screenshots/history.png)

The [rendering upgrade](docs/rendering.md) includes the current measurements, visual comparisons and hardware fallbacks. Try **C** three times from the initial camera for the street view. In **Setup**, choose Rain and an evening start hour for reflected storefronts. **H** hides or restores the controls. The bundled academic report and slides retain their original screenshots and measurements from the first release.

Press **G** or click **Learn ASTRA** to open the guided tour, live event viewer and offline viva practice. Start reading [Project explained](PROJECT_EXPLAINED.md) and the [Beginner guide](BEGINNER_GUIDE.md). The printable [flowchart](SYSTEM_FLOWCHART.pdf) and [quick reference](PROJECT_QUICK_REFERENCE.pdf) accompany the guides.

## Launch on Windows

1. Download **ASTRA.exe** from the latest release and double-click it. The Windows executable contains the fonts, shaders, textures and presentation source listings needed by the graphical application. Use the space bar to pause, the period key to advance 100 ms and **Talk** for the guided presentation. Close the window with its title-bar X or Alt+F4.
2. Download **academic.exe** for the numbered terminal menu. The optional ZIP contains the project source, documentation and scenarios. Extract it to use these files.

```powershell
.\academic.exe --demo
.\academic.exe scenarios\05.ast
```

The development workspace stores both executables in `dist/ASTRA`. The distribution runs without an IDE. The Windows x64 build uses a static C runtime and local Raylib. A working desktop OpenGL 2.1 driver is required for the 3D window. Use a 1280 by 720 or larger screen. The window has a minimum client area of 1100 by 680.

## Try one incident

Pause, open **Rescue**, select J12 and click **Report**. Open **DSA** and choose **Heap** to see the waiting incident. Select **Step tick**. The heap loses one entry when a unit is available. Return to **Rescue** to see the assigned route. Resume at 4x, inspect **Hospitals** and follow admissions. In **Build**, click the preset name to cycle scenarios. Switching presets and Reset discard the current run, so use Save session first when needed.

## Project guide

- [Controls and troubleshooting](docs/manual.md)
- [Data structures, algorithms, state and file formats](docs/engineering.md)
- [Faculty traceability, nine-minute walkthrough and viva](docs/evaluation.md)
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
