<h1 align="center"><img src='resources/icon.png' width='128'/></h1>

> A simple program for checking the coverage of a photogrammetric model with images and visualizing GSD (ground sampling distance) using GPU acceleration.

## 📸 Screenshots
|Coverage|GSD|
|-|-|
|<img src="resources/screenshot coverage.png"/>|<img src="resources/screenshot gsd.png"/>|

## ✨ Features
- Fast coverage analysis for photogrammetric models — calculates how many photos observe each vertex of the 3D model
- GSD (ground sampling distance) visualization
- GPU‑accelerated calculations
- Plugin system for custom photos dataset formats
- Support for large datasets (millions of vertices)

## ⚡ Fast
The program uses optimized, custom-made algorithms and compute shaders to offload computations to the graphics card. It works for large datasets.

### Benchmarks
All benchamarks for 1022 photos, depth map size: 1024x1024, no OVR, rtx 3060 laptop
|Number of vertices|Loading model time|Analyzing time|
|-|-|-|
|105 005|0s|0s|
|587 802|0s|1s|
|4 901 647|3s|2s|

## 🖥️ System requirements
- GPU with OpenGL 4.5 support and optional OVR support.
- VRAM usage depends on the model size, number of photos, and selected depth map resolution.
- RAM usage depends on the number of vertices in the model.
- Windows 11. The code should compile on other systems without any major changes, but it has not been tested. (See [#Commercial usage](#commercial-usage))

## 🧩 Plugins
Officially supported file formats for photos:
- [BlocksExchange XML/XMLZ format](https://docs.bentley.com/LiveContent/web/ContextCapture%20Help-v18/en/GUID-59E6CC36-F349-4DE0-A563-FFC47296A624.html)

To create your own plugin:
1. See the example in `plugins/BlocksExchange`
2. Implement the `ICameraLoader` interface from the SDK
3. Export the plugin using the provided C API
4. Place the compiled shared library in the `plugins/` directory

If you need help or want us to implement a format for you, see [#Commercial usage](#commercial-usage).

## ⚠️ Limitations
- Although  the program uses Assimp with double precision to import models, models with large coordinate values (e.g. georeferenced) may become distorted. See https://github.com/assimp/assimp/issues/6659 and https://github.com/assimp/assimp/issues/6362 .
- Z axis is always up.
- Imported photo locations must be in the same coordinate system as the model.
- Only one photogroup is supported - all photos should have the same parameters.
- AMD GPUs (and some NVIDIA drivers) can lead to wrong results when using OVR.
- GSD is displayed in cm/pixel.

## 🚀 How to install
### Windows
Download Windows portable release from the Releases tab.

### Compile from source
You will need [CMake](https://cmake.org) and [vcpkg](https://vcpkg.io/) installed. To build the project in debug configuration use:
```
cmake -S. -Bbuild -DCMAKE_TOOLCHAIN_FILE="C:\vcpkg\scripts\buildsystems\vcpkg.cmake"
cmake --build build
```
or if you want to build in release configuration:
```
cmake -S. -Bbuild -DCMAKE_TOOLCHAIN_FILE="C:\vcpkg\scripts\buildsystems\vcpkg.cmake"
cmake --build build --config Release
```
Change `DCMAKE_TOOLCHAIN_FILE` path to point to your vcpkg installation directory.

The main executable can be found in the `build/(Debug or Release)` directory.

<h2 id="commercial-usage">💼 Commercial usage & custom requirements</h2>

If you wish to use the software for commercial purposes or need additional features, please contact us: [https://interactivemaps.xyz/#contact](https://interactivemaps.xyz/#contact)