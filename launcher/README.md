# FluidX3D Case Launcher

The Qt launcher lets you select a sample setup, configure its total LBM time
steps, and save periodic VTK snapshots of density, velocity, and cell flags.
During a run, carriage-return progress updates replace the current terminal
line and update the progress bar.

Build the launcher with Qt 6 Widgets and CMake:

```powershell
cmake -S launcher -B launcher/build -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64
cmake --build launcher/build --config Release --target FluidX3DLauncher
```

On Debian/Ubuntu Linux, install CMake, a C++ compiler and Qt 6 Widgets development files
(see the [Linux build guide](../docs/linux-build.md) for the OpenCL/X11 dependencies):

```sh
sudo apt install cmake build-essential qt6-base-dev
cmake -S launcher -B launcher/build -DCMAKE_BUILD_TYPE=Release
cmake --build launcher/build --parallel
./launcher/build/FluidX3DLauncher
```

The generated FluidX3D executable is built in the `Release` configuration.
Cases with interactive graphics open the FluidX3D window in the paused state;
press `P` in that window to start/pause the simulation and `Esc` to quit.

The launcher selects a case by temporarily rewriting `src/setup.cpp` and
`src/defines.hpp` (using the current working tree as the reference), builds the
project, runs FluidX3D, and restores both files when the run ends. The files as
they were before the launcher touched them are also copied to
`build/launcher-backup/` for crash recovery. Do not edit those two files while a
launcher run is active; the launcher refuses to overwrite external edits during
restore.

The total-step field is optional. Leaving it blank keeps the selected setup's
original value. Cases without an `lbm_T` declaration cannot override it. For
cases whose interactive path otherwise calls `run()` without a bound, the
launcher passes `FLUIDX3D_TOTAL_STEPS` so the simulation stops at the requested
step. Interactive graphics setups that use `lbm_T` directly are bounded by the
rewritten `lbm_T`.

Snapshots are written as timestamped `rho`, `u`, and `flags` VTK files at the
selected interval. A final snapshot is written when the run reaches its total
step target; if a setup advances in chunks, that can be the first step at or
after the target. Open-ended setups without a finite target only write the
periodic snapshots.

The launcher communicates with FluidX3D through these environment variables:

- `FLUIDX3D_VTK_SAVE_INTERVAL`: snapshot interval in time steps.
- `FLUIDX3D_VTK_SAVE_PATH`: output directory.
- `FLUIDX3D_TOTAL_STEPS`: optional finite run target (set when the total-step
  field was applied).

Before building, the launcher checks STL files referenced by the selected case
(`read_stl`/`voxelize_stl`) and reports missing files. The project's CMake build
copies the `stl/` and `skybox/` asset directories to the parent of the executable
directory (for example `build/stl/` and `build/skybox/` for a single-config
Linux build, or `build/bin/stl/` and `build/bin/skybox/` for Visual Studio).
