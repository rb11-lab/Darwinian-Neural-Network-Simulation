# Darwinian Neural Network Simulation

## Project Overview

This is a C++17 project that demonstrates a simple evolutionary neural network. Agents use a small feed-forward network to move around a 2D map and collect food. Raylib is used to show the simulation.

The project also includes automated tests and a headless experiment. Raylib is pinned to 5.5 and downloaded by CMake with FetchContent.

## How It Works

Each agent has:

- 3 inputs: relative food direction, normalized food distance, and normalized energy.
- 4 hidden neurons.
- 2 outputs: movement strength and steering strength.
- `tanh` activation.

The genetic algorithm sorts agents by fitness, keeps the top 20 percent as elites, and creates children using Uniform Crossover. It mutates selected weights with a small random change. Agents lose energy while moving and gain energy and fitness by eating food.

The simulation and experiments use fixed random seeds where supported. This makes repeated tests easier to compare.

## Build and Run

Requirements:

- Windows x64
- CMake
- A C++ compiler
- Ninja only for the Ninja presets below

CMake 3.21 or newer is required for CMake presets.

For a graphical Release build:

```powershell
cmake -S . -B build-release -A x64 -DCMAKE_BUILD_TYPE=Release -DBUILD_APP=ON -DBUILD_TESTING=ON
cmake --build build-release --config Release
.\build-release\Release\darwinian_sim.exe
```

For a headless build:

```powershell
cmake -S . -B build-headless -A x64 -DCMAKE_BUILD_TYPE=Release -DBUILD_APP=OFF -DBUILD_TESTING=ON
cmake --build build-headless --config Release
ctest --test-dir build-headless -C Release --output-on-failure
```

Press `SPACE` in the application to change the simulation speed.

Graphical launch is tested separately on a Windows machine with an OpenGL 3.3-compatible graphics driver. GitHub-hosted Windows runners are used for compilation, CTest, dependency checks, ZIP extraction, and the packaged `--self-test` mode, because their graphics environment may not support Raylib's OpenGL 3.3 context.

The packaged executable has a lightweight headless check:

```powershell
.\bin\darwinian_sim.exe --self-test
```

It initializes and updates the simulation without creating a graphics window.

To create a portable Windows ZIP:

```powershell
cmake -S . -B build-package -A x64 -DCMAKE_BUILD_TYPE=Release -DBUILD_APP=ON -DBUILD_TESTING=OFF
cmake --build build-package --config Release --target portable_zip
```

Extract `Darwinian-Neural-Network-Simulation-windows-x64.zip` and run `bin\darwinian_sim.exe`.

The Windows ZIP contains the application and its Raylib license. MSVC builds use the static C/C++ runtime. GNU builds use static linking for `libgcc`, `libstdc++`, and MinGW runtime dependencies. Windows system DLLs are not copied because they are provided by Windows.

### Ninja Presets

The repository includes two Ninja presets:

- `windows-ninja-app` for the graphical application and tests.
- `windows-ninja-headless` for the headless test and experiment targets.

Ninja must be installed and available in `PATH`. Open a Visual Studio x64 developer shell when using MSVC, or add a compatible GNU compiler to `PATH` for a GNU build.

Configure and build the graphical preset:

```powershell
cmake --preset windows-ninja-app
cmake --build --preset windows-ninja-app
ctest --test-dir build-ninja-app -C Release --output-on-failure
```

Configure and build the headless preset:

```powershell
cmake --preset windows-ninja-headless
cmake --build --preset windows-ninja-headless
ctest --test-dir build-ninja-headless -C Release --output-on-failure
```

## Tests

The project has 7 automated test functions in `simulation_tests`. CTest runs them as one test target. They cover neural network forward passes, crossover, mutation, metabolism, elitism, deterministic simulation, and invalid arguments.

Run all tests:

```powershell
cmake -S . -B build-test -A x64 -DCMAKE_BUILD_TYPE=Release -DBUILD_APP=OFF -DBUILD_TESTING=ON
cmake --build build-test --config Release
ctest --test-dir build-test -C Release --output-on-failure
```

## Experimental Results

The reported experiment results were obtained using GCC 16.1.0. Results may differ between compilers and standard library implementations.

The experiment used 3 training seeds (`42`, `123`, `777`) and 5 independent evaluation seeds (`2027`, `2028`, `2029`, `2030`, `2031`). It ran 50 agents, 100 food items, 20 generations, and 3600 steps per generation.

Across all 15 paired baseline/evolved evaluations, mean food eaten changed from 2.53 for the baseline to 5.13 for the evolved genomes. One of the 3 training seeds showed worse independent evaluation results than its baseline for at least one measure. These results show seed-dependent behavior, not guaranteed convergence or a generally universal improvement.

Raw training data is in [experiments/results/evolution_results.csv](experiments/results/evolution_results.csv). Raw independent evaluation data is in [experiments/results/evaluation_results.csv](experiments/results/evaluation_results.csv).

To reproduce the experiment:

```powershell
cmake -S . -B build-experiment -A x64 -DCMAKE_BUILD_TYPE=Release -DBUILD_APP=OFF -DBUILD_TESTING=OFF
cmake --build build-experiment --config Release --target evolution_experiment
.\build-experiment\Release\evolution_experiment.exe
```

The executable writes `evolution_results.csv` and `evaluation_results.csv` in the directory from which it is run.

## Limitations

- This is a small personal C++ project, not a calibrated scientific benchmark.
- The fitness function is a simple heuristic.
- Food and agents interact only through nearest-food distance.
- Agent-to-agent collisions are not implemented.
- Improvements depend on random seeds and may change with mutation or fitness settings.
