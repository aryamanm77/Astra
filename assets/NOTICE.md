# Asset credits

The Meridian district geometry, vehicle models, interface symbol, icon and GLSL effects were constructed for this project. The screenshots are captures of the native program. The two-page visual guide supplied by the project owner informed composition and layout. Its images are not bundled.

- [Raylib 5.5](https://github.com/raysan5/raylib/releases/tag/5.5), Ramon Santamaria and contributors. See third_party/raylib-5.5/LICENSE. The source build uses the upstream library and bundled dependencies, including GLFW. Their notices remain in the original distribution files.
- [IBM Plex Sans](https://github.com/google/fonts/tree/main/ofl/ibmplexsans) is included as plex.ttf. See OFL.txt for the SIL Open Font License and attribution.
- The client uses the operating system's Segoe UI Bold font if present. This font is not redistributed. The local Plex file is the fallback.
- No external model or audio packs are required.

## Material sources for the rendering upgrade

The application loads the following original 1K JPEG maps from assets/materials. Each set contains diffuse colour, OpenGL normals and packed ambient occlusion, roughness and metallic channels. They are published by Poly Haven under [CC0](https://polyhaven.com/license). The renderer builds its own mipmapped atlases at startup. No online requests are made by the application.

| Source | Local filename prefix | Surfaces |
|---|---|---|
| [Asphalt 02](https://polyhaven.com/a/asphalt_02) | asphalt_02 | Carriageway and rain highlights |
| [Concrete Wall 004](https://polyhaven.com/a/concrete_wall_004) | concrete_wall_004 | Paving, concrete, plaster and roof details |
| [Red Brick 03](https://polyhaven.com/a/red_brick_03) | red_brick_03 | Masonry |
| [Grass Path 2](https://polyhaven.com/a/grass_path_2) | grass_path_2 | Landscaped ground, planting beds and medians |

The sign, foliage, smoke, cylindrical reflection environment, irradiance and reflectance lookup textures are generated locally by the C renderer. The shop and street names are fictional.
