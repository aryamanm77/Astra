# ASTRA rendering upgrade

## Inspection and priorities

The local Git tag `astra-pre-rendering` points to 4b5d1ce0bda03943e5324e9873f9ffe9fb44d2d6. It preserves the working project from before the overhaul. The comparison images below come from the Windows executable with seed 42. The supplied visual guide informed the elevated camera, street scale and dark controls.

| View | Earlier capture | Updated capture |
|---|---|---|
| Opening intersection | [Original](baseline/overview.png) | [Current](screenshots/overview.png) |
| Morning rush | [Original](baseline/history.png) | [Current](screenshots/history.png) |
| Wet evening | [Original](baseline/night.png) | [Current](screenshots/night.png) |

![Rush hour at J12](screenshots/history.png)

The original renderer assigned constant brightness to each side of a box, drew windows in a flat shader and approximated the sun with fixed decals. Vehicle geometry was rebuilt from primitives each frame. We prioritized surface normals and lighting, then physical details on the road and building facades, reusable vehicle geometry, camera and overlay clarity, and finally the cost of drawing a whole district.

## Rendering pipeline

1. **Geometry.** `src/world.c` creates a batch for each of 25 junctions and 36 blocks. The graph controls which road approaches exist. The mesh builder uploads normals, UVs, colour and a surface index. It releases the CPU geometry after upload. Slab edges, piers, setback glass, balconies, storefronts, equipment, paving and curbs have separate surfaces. Some details such as muntins and blinds are shader patterns.
2. **Assets.** `src/lighting.c` packs twelve local texture files into three mipmapped pages. Four sets share colour, OpenGL normals and packed occlusion, roughness and metallic channels. The renderer requests 4x anisotropic filtering. Other materials use parameters from their surface IDs. Signs, leaf cards, smoke, an environment probe, a small irradiance map and a split-sum reflectance table are generated in C. See [asset sources and license](../assets/NOTICE.md).
3. **Sun and shadows.** The simulation clock sets sun direction, sky colour, artificial lighting and exposure. The shadow pass packs depth into two colour channels for GLSL 1.20. A snapped local map covers 114 metres, with a 410-metre second cascade on High and above in dry conditions. Distant overviews use one wider map. A change in light direction, coverage, resolution or camera cutaway invalidates the relevant maps. The shader applies slope-dependent bias and a selectable four-tap filter. Moving vehicles use approximate contact footprints.
4. **Materials.** `shaders/district.fs` decodes sRGB, applies linear lighting with a Cook–Torrance specular term, GGX distribution, Schlick Fresnel and Smith visibility, then uses a filmic curve. Low and Performance simplify the diffuse path. High and above sample the generated irradiance and reflectance tables. Reflection blur uses mipmaps. The environment probe represents a generic skyline. Ultra and Cinematic request an RGBA16F buffer for static geometry and check its actual format. Other geometry is tone mapped in the forward shader. The desktop window remains SDR.
5. **Reflections.** On wet streets Balanced and higher render static facades from a mirrored camera into a half-resolution target. The shader projects and distorts the reflection with the street surface. The driver needs framebuffer and depth texture support. Reflections exclude passing traffic. Light pools, vehicle beams, fire and the illuminated windows use bounded approximations.
6. **Traffic.** `src/vehicles.c` builds two mesh detail levels for each of the ten existing classes. Meshes are shared, with per-draw paint, steering, brake and wheel parameters. Axle rotation follows simulated distance. `src/render.c` draws cubic paths with lane-aligned entry and exit tangents. It places staged response units in curb bays and draws civilians after they enter the graph. Registered fleet counts include staged vehicles.
7. **Reuse.** A camera-stable pass stores static colour and depth. Camera, dimensions, light settings, weather, fire location, time buckets or quality changes trigger a rebuild. Depth is copied to the active target before drawing moving objects. Live traffic, signals, people, particles and the interface redraw each frame. During clear daylight motion, Low and Performance use a cheaper shader. If the cache cannot be created, the renderer draws directly. Missing main shaders activate the vertex-colour fallback.

![Street after rain](screenshots/rain.png)

## Measurements on the development computer

Intel Core i3 540 with four logical CPUs, Intel HD Graphics driver 8.15.10.2900, OpenGL 2.1 and GLSL 1.20. The original source and executable were inspected before edits. The corresponding source and packaged C core remained unchanged throughout. Two Windows GPU counter methods returned no samples for this OpenGL process. GPU utilization is unknown.

| Run | Full 1280 × 720 | Eco 896 × 504 | Process CPU | Peak sampled working set |
|---|---:|---:|---:|---:|
| [Before, 174 frames](../benchmarks/render-before.txt) | 23.3 FPS · 42.9 ms | 21.9 FPS · 45.7 ms | 20.3% | 85.7 MiB |
| [After, 174 frames](../benchmarks/render-matched.txt) | 34.5 FPS · 29.0 ms | 49.8 FPS · 20.1 ms | 21.5% | 144.7 MiB |
| [Extended, 212 frames](../benchmarks/render-release.txt) | 20.4 FPS · 49.0 ms | 51.4 FPS · 19.5 ms | 19.4% | 177.0 MiB |
| [Forced shader fallback](../benchmarks/render-fallback.txt) | 29.4 FPS · 34.0 ms | 32.9 FPS · 30.4 ms | 23.9% | 91.4 MiB |

Each fixed camera interval covers 50 frames of Morning rush at Performance. Frame time is 1000 divided by measured FPS. The paired workload uses a 1280 × 720 window for both scales. CPU percentage is process CPU time divided by elapsed time and logical processor count over the full capture, including initialization and PNG writing. Working set was sampled every 200 ms. This excludes GPU memory.

The extended run activated RGBA16F and measured **18.5 FPS (54.1 ms)** over 25 moving orbit frames at 70% scale. Motion invalidates the static view. The first uncached prototype measured 9.1 FPS at full size. Static reuse reduces shading work while adding memory cost. System load materially affected short runs, so these samples cannot establish sustained performance. The measurements in the report, presentation and earlier graphics logs describe the first release.

## Reproduce

From a writable, disposable package copy, run the commands below. Capture replaces the named PNG files in the working directory. On Windows the pipeline waits for the GUI process. `--short` stops after the original 174-frame workload.

```powershell
.\ASTRA.exe --capture --short | Tee-Object -FilePath capture-short.txt
.\ASTRA.exe --capture | Tee-Object -FilePath capture-full.txt
.\academic.exe --demo
```

The capture checks all 16 pairings at J12 for continuous sampled positions and finite headings, verifies that both levels of all ten vehicle models have geometry and compares every byte of the City before and after the rendering pass. Early exit or a failed invariant returns a nonzero status. The [four academic suites](../benchmarks/render-regression.txt) run separately under CTest. The fallback test used a separate copy with the shaders directory omitted.

## Scope and limitations

- This is a stylized educational model. Building families repeat. Tree crowns use intersecting cutouts. Some props, pedestrians and truck bodies remain visibly simplified. The supplied reference has greater detail and realism.
- The renderer uses batched forward shading and shared vehicle meshes. It has no clustered light grid, hardware instancing, physically convolved reflection pyramid or full-scene HDR output. The normal perturbation, exposure, headlights and street lighting are approximations. Reflections, scene lighting and shadow maps use cached updates. Rapid movement can change the visible level of detail.
- Each directed road still uses a single simulation FIFO. The visual turn checks do not prove collision avoidance. Entry, departure, service staging and pedestrian corners can still produce sudden changes, crowding or overlap. Long vehicles may reach across markings. A full body-occupancy solver would change the simulation and requires its own regression work.
- Testing used one Windows adapter. Other drivers, Linux, long GPU stress runs and leak instrumentation of the graphical process remain unverified. The first release's sanitizer results apply to the C core and CLI only.
