# OpenGL Village Scene

A real-time coastal village built in C++20 and GLSL for Newcastle University's Advanced Graphics for Games module (CSC8502). Follow the camera tour through the village or switch to free flight to inspect the lighting, animated characters and terrain.

![Village at sunset, surrounded by water](docs/screenshots/image4.jpg)

| Village square | Farmhouse |
| --- | --- |
| ![Residents near the fountain](docs/screenshots/image2.jpg) | ![Farmhouse and fences](docs/screenshots/image3.jpg) |

[Daytime overview](docs/screenshots/image1.jpg) · [Fields and coastline](docs/screenshots/image5.jpg)

## Rendering and simulation

- **Scene graph.** [VillageSceneNode](Coursework/VillageSceneNode.h) stores local and world transforms. [Scene traversal](Coursework/RendererScene.cpp) draws enabled nodes and filters shadow casters for the depth pass.
- **Lighting.** [RendererLighting.cpp](Coursework/RendererLighting.cpp) handles shadows and lighting. The shadow map is 4096 × 4096. Toggle the lamps to inspect their contribution.
- **Environment.** [Terrain](Coursework/RendererTerrain.cpp), [glTF buildings](Coursework/RendererBuildings.cpp), water and the skybox use dedicated rendering code and [GLSL shaders](Shaders).
- **Motion.** [NPCs](Coursework/RendererNPC.cpp), [animals](Coursework/RendererAnimals.cpp) and [traffic](Coursework/RendererTraffic.cpp) update alongside the [camera tour](Coursework/RendererCamera.cpp).
- **Post-processing.** [Bloom](Coursework/RendererPostProcessing.cpp) extracts bright areas, blurs them horizontally and vertically, then composites them with the scene. Colour correction and bloom can be toggled independently.

## Build and run

1. On Windows, install Visual Studio 2022 with Desktop development with C++, MSVC v143 and a Windows SDK. Use an OpenGL 4.0 or newer graphics driver supporting GLSL 4.00.
2. Open [CSC8502_Coursework.sln](CSC8502_Coursework.sln) and choose **Release | x64**. The solution builds the nclgl project alongside Coursework.
3. Right-click **Coursework** and select **Set as Startup Project**. Build the solution and run with **Ctrl+F5**.
4. The application requests a 2560 × 1440 window in [main.cpp](Coursework/main.cpp). Adjust the dimensions there if needed.

If assets do not load, check that **Coursework → Properties → Debugging → Working Directory** is set to `$(ProjectDir)`. When starting the executable outside Visual Studio, use the `Coursework` directory as the working directory. Keep the sibling asset folders in their original locations.

## Controls

| Key | Action |
| --- | --- |
| T | Switch between the initial camera tour and free flight |
| R | Restart the active tour |
| W A S D / Mouse | Move / look around in free flight |
| Q / E | Ascend / descend |
| Shift | Move faster |
| F7 / F8 / F9 | Toggle colour correction / bloom / lamps |
| Esc | Exit |

## Credits and access

Private coursework archive. The application in `Coursework/` builds on Newcastle University's `nclgl` framework and includes third-party code and assets. The screenshots come from the project report.

- [Low_poly Small_town by Riyan](GLTF/Buildings/license.txt), CC BY 4.0. See the [adaptation notes](GLTF/Buildings/MODIFICATIONS.txt).
- [Generic passenger car pack by Comrade1280](GLTF/Cars/license.txt), CC BY 4.0.
- [GLTF loader dependencies](nclgl/Extra/) and [support libraries](Third%20Party/).

Keep this copy private. Before publishing any material, confirm coursework permissions and asset redistribution rights. The asset credits above do not establish rights for every bundled file.
