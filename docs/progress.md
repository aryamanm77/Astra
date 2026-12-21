# Verification record

| Milestone | Delivered and checked | Remaining scope |
|---|---|---|
| 1. Foundation | CMake, MSVC, local Raylib, OpenGL 2.1 probe on Intel HD. Reviewed both pages of the later visual reference PDF. | Linux build and other driver families untested. |
| 2. Academic C | Four CTest targets including CLI demo and direct structure checks. | BST is unbalanced by design. Only the doubly linked registry is needed here. |
| 3. Simulation | Fixed 10 Hz ticks, deterministic seed, 10 preset replays, lane consistency and signal transitions. | No selectable tick frequency. One FIFO per road direction, simplified phase priorities. |
| 4. District | Procedural 3D city, route arrows, selection, orbit and overview. Inspected actual 1440 by 810 and 1280 by 720 captures. | Limited building types, approximate bus bays, no full building inspection, camera collision system or independent free-flight mode. |
| 5. Response | J2 detour, J6 admission, shortage recovery, concurrent dispatch and flood evacuation checks. | Interchangeable beds, abstract fire and limited facility and shelter modeling. Sensors measure aggregate counts, not camera or LiDAR streams. |
| 6. Interface | Paused via UI, reported a J12 accident, stepped to Responding and observed its route. Verified L, snapshot sorting, app icon and exit after retaining fast input edges. | All controls have not had exhaustive manual testing. Some panels show a bounded subset. High-DPI layouts and full keyboard accessibility need review. |
| 7. Rendering | GLSL 1.20 materials, batched meshes, frustum culling, simple shadows, rain, illuminated windows and six rendering presets. Tested Full and Eco at 1280 by 720 and resized the offscreen target at 1200 by 700. | The automatic scale thresholds need longer testing. No HDR, true shadow maps, PBR, SSR, full post-processing, GPU instancing, detailed wheel steering or sound system. Visual fidelity is stylized and lower than the reference. |
| 8. Education | Seven laboratory tabs, independent practice state, operations, graph trace, 22 native topics, presenter cues and C source display. | Operation history is selective, and some views truncate larger collections. No complete reversible heap animation or full simulation rewind. Timing is a script, not a measured nine-minute recital. |
| 9. Verification | Four suites passed in Windows x64 Release and x86 AddressSanitizer builds. Original replay test exposed a padding difference after a closure flag. Explicit integer storage removed that nondeterministic byte. | ASan did not cover graphics. No Linux, UBSan, prolonged GPU leak or physical network-disconnect test. |
| 10. Delivery | Windows build folder, local scenarios, complete project sources, report, slide deck, walkthrough, test logs and unmodified screenshots. | Fill in identity fields. Certificate approval belongs to the institution. |

## Follow-up work

The next engineering steps are explicit turn-lane geometry, a junction occupancy model that follows each vehicle through its entire turn, full event playback across all structures and broader GPU testing. The implementation prioritizes the faculty assignment. It is not a production dispatch platform.

## Interpreting the evidence

The benchmark is one seeded 600-second rush comparison. Adaptive timing yielded 639 completed journeys and 8 resolved incidents, compared with 636 and 9 for fixed timing. The report's 29.7 FPS illustration comes from an earlier rendering build on Intel HD at 1280 by 720. Input handling, the window icon, frustum culling, resolution scaling and the Setup frame average changed after the report captures. The C model is unchanged.

The final two 50-frame trials measured 28.4 and 31.1 FPS at full size and 26.6 and 30.7 FPS in Eco. These short samples do not establish sustained performance or a consistent benefit from Eco. See [release measurements](../benchmarks/package-check.txt) and the two paired logs. For the slowest machines use the standalone academic demonstration.
