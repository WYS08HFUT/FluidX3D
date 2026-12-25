# Building FluidX3D on Linux

CMake detects the **target** operating system when configuring. Windows keeps
its existing bundled import library, Win32 system libraries and resource file.
Linux uses the installed OpenCL ICD loader and (only for interactive graphics)
system X11/Xrandr libraries, without linking the repository's bundled x86-64
Linux binaries. The existing OpenCL C/C++ headers are retained for source
compatibility. There is no GPU-vendor-specific compiler requirement.

## Dependencies (Debian / Ubuntu)

```sh
sudo apt update
sudo apt install build-essential cmake ocl-icd-opencl-dev clinfo
```

Install an OpenCL ICD for the actual device: the GPU vendor's supported driver,
or `pocl-opencl-icd` for a CPU-only smoke test. The loader and development
headers alone do **not** provide a compute device. Check with `clinfo -l`.

For interactive X11 graphics also install:

```sh
sudo apt install libx11-dev libxrandr-dev
```

For the optional Qt launcher install `qt6-base-dev` as well. A graphical
desktop (or an X server) is required to run interactive cases; headless
simulation and file export do not require X11.

## Build and run

From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
./build/bin/FluidX3D
```

The default `src/defines.hpp` selects `BENCHMARK`, so this executable runs the
full benchmark. It can use significant memory and time. The asset directories
are copied to the parent of the executable directory (`build/stl` and
`build/skybox` in the example).

When selecting a graphical setup in `src/setup.cpp`, disable `BENCHMARK` and
enable `INTERACTIVE_GRAPHICS` in `src/defines.hpp`. On Linux,
`FLUIDX3D_ENABLE_X11=AUTO` (the default) detects these active definitions and
reconfigures when the header changes. `ON` forces X11 linkage and `OFF`
requires a non-interactive configuration. For an existing cache set explicitly
with `OFF`, pass `-DFLUIDX3D_ENABLE_X11=AUTO` when switching cases.
`GRAPHICS` (file rendering) and `INTERACTIVE_GRAPHICS_ASCII` do not require
native X11 linkage.

The legacy `make Linux` / `make Linux-X11` targets and `make.sh` also use
system Linux libraries. Clean before changing build modes.

## Finite OpenCL smoke test

With the default BENCHMARK configuration (D3Q19, SRT, FP16S), use a **separate
build directory** to select the small test setup, leaving the application
benchmark and source configuration unchanged:

```sh
cmake -S . -B build/smoke -DCMAKE_BUILD_TYPE=Release -DFLUIDX3D_SMOKE_TEST=ON
cmake --build build/smoke --parallel 2
ctest --test-dir build/smoke --output-on-failure
```

The executable initializes a 16³ periodic lattice, compiles and executes the
real OpenCL LBM kernels for four steps, reads density and velocity back and
checks that all 4,096 cells remain finite and near stationary equilibrium.
A failing numerical check returns nonzero. This is a portability smoke test,
not a CFD accuracy or GPU-performance benchmark.

## Qt launcher

```sh
cmake -S launcher -B launcher/build -DCMAKE_BUILD_TYPE=Release
cmake --build launcher/build --parallel 2
./launcher/build/FluidX3DLauncher
```

Alternatively configure the root project with
`-DFLUIDX3D_BUILD_QT_LAUNCHER=ON`. The launcher configures the Linux runner with
automatic X11 selection, then chooses the platform's native executable without
a Windows `.exe` suffix. See [launcher usage](../launcher/README.md).

## Linux validation record

Tested on Debian 13 (x86-64), GCC 14.2, CMake 3.31.6, Qt 6.8.2,
OpenCL 3.0 with PoCL 6.0 CPU ICD. Development packages were extracted into a
private dependency prefix on the cloud host; CMake found them through
`CMAKE_PREFIX_PATH`. This cloud container lacks Linux CPU topology sysfs;
PoCL was configured with a bounded 2 GiB memory limit, two worker threads and
a synthetic hwloc topology. The OpenCL calculations ran on the actual CPU,
not a mocked ICD or simulated numerical result.

- Release headless build and original Makefile's Linux target pass.
- The root CMake build with the Qt launcher enabled passes, even when X11
  discovery is disabled for the headless configuration. The launcher starts
  with Qt's offscreen backend.
- A disposable source copy with interactive graphics enabled builds and links
  to `libX11.so.6`, `libXrandr.so.2` and `libOpenCL.so.1`. Disabling X11
  explicitly for that configuration or making the package unavailable fails
  configuration as intended.
- CTest runs the real 4-step OpenCL smoke test: 1/1 passed, all 4,096 cells
  checked. Asset copies match the source files.
- No physical GPU, Windows host or interactive desktop was available. Native
  X11 rendering, Qt case selection/build/run end-to-end, the full benchmark and
  Windows execution are not claimed as tested.
