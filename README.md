# OpenGL Village Scene

**[Watch the 2:34 demo on YouTube](https://www.youtube.com/watch?v=O5NqyomTqZk)** · [Rendering](#rendering-and-simulation) · [Build](#build-and-run) · [Controls](#controls)

[![Watch the camera tour of the coastal village at sunset](docs/screenshots/image4.jpg)](https://www.youtube.com/watch?v=O5NqyomTqZk)

A real-time coastal village rendered in **C++20, OpenGL and GLSL**. The camera follows a scripted route around the village. Press **T** to take control and explore at ground level.

## How the camera moves

The tour interpolates the camera position and its look-at target along separate Catmull–Rom splines. This lets the camera turn towards a landmark while continuing along its route. In free flight, the same scene can be inspected with the mouse and keyboard.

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
4. The application requests a 2560 × 1440 full-screen display mode in [main.cpp](Coursework/main.cpp). Adjust the dimensions there if needed.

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

## Project credits

**Berkay Mustafaoğlu** · MSc Computer Game Engineering, Newcastle University · CSC8502

The village application and shaders are in [Coursework](Coursework/) and [Shaders](Shaders/). The project builds on Newcastle University's [nclgl](nclgl/) teaching framework. Third-party code and assets retain their respective rights and licences.

- [Low_poly Small_town by Riyan](GLTF/Buildings/license.txt), CC BY 4.0. See the [adaptation notes](GLTF/Buildings/MODIFICATIONS.txt).
- [Generic passenger car pack by Comrade1280](GLTF/Cars/license.txt), CC BY 4.0.
- [GLTF loader dependencies](nclgl/Extra/) and [support libraries](Third%20Party/).
