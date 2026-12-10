# raytracer

A ray tracer written in C++20, built step by step with TDD — HETIC student project.

- Discovery report: [docs/discovery/discovery-report.md](docs/discovery/discovery-report.md)
- Architecture decisions: [docs/adr/](docs/adr/)
- Domain model: [docs/domain/domain-model.md](docs/domain/domain-model.md)
- How to contribute: [CONTRIBUTING.md](CONTRIBUTING.md)
- Code of conduct: [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md)
- Licence: [Apache-2.0](LICENSE)

## Getting started (dev container, recommended)

The dev container gives everyone the same Linux, compiler (GCC/Clang), CMake and debugger,
whatever their OS.

1. Install [Docker Desktop](https://www.docker.com/products/docker-desktop/) (or Docker Engine on Linux) and start it.
2. Open the project in an editor that supports dev containers:
   - **VS Code** with the *Dev Containers* extension: run *Dev Containers: Reopen in Container*.
   - **Zed**: accept the prompt, or run `projects: open dev container`.
3. Run every command below in the editor terminal, inside the container.

> **Windows:** clone the repository inside WSL, otherwise Git may convert line endings and break the `Makefile`.

## Build, run, test

| Command      | What it does                             |
|--------------|------------------------------------------|
| `make build` | configure and compile (`build/unix-debug`) |
| `make run`   | build, then render a scene file          |
| `make worker CONTROLLER=host:port GROUP=name LOGIN=login` | build, then start a worker of the farm (ADR 0026) |
| `make test`  | build, then run the tests                |
| `make clean` | delete the build folder                  |

`make run` renders the scene file `scenes/demo.json` to `image.jpg` (at the project root): a red ball and a blue triangle lit by the sun on a polished grey floor, under a blue sky. `make test` ends with `100% tests passed`.

- Another scene: `make run SCENE=path/to/set.json`. The format is the partner studio's JSON (ADR 0022).
- An optimised build: `make PRESET=unix-release run`.
- The partner studio's first set (1920 × 1080, a monkey of 967 triangles), copied from
  `client/set-1/` of the RFC repository, with their render `scenes/set-1/set.png` to compare
  with: `time make PRESET=unix-release run SCENE=scenes/set-1/set.json`.

The same thing with CMake directly:

```sh
cmake --preset unix-debug          # configure
cmake --build --preset unix-debug  # compile
./build/unix-debug/raytracer scenes/demo.json  # run
ctest --preset unix-debug          # test (CTest does not compile: build first)
```

### Windows without the container

Requires Visual Studio 2022 (C++ workload), CMake ≥ 3.25 and Git.

```powershell
cmake --workflow --preset windows-debug          # configure, build, test
cmake --build --preset windows-debug-run         # run
cmake --build --preset windows-debug-clean       # clean
```

## Tests and TDD

Tests use [Catch2 v3](https://github.com/catchorg/Catch2), downloaded automatically on the first
configure (internet needed once), and are run by CTest.

- Production code goes in `src/`, one folder per concept (`src/math/`, ...), and is compiled into
  the `raytracer_core` library. Includes start from `src/`: `#include "math/vector.h"`.
- Tests mirror `src/` (`tests/math/test_vector.cpp`) and link against `raytracer_core`.

TDD loop:

1. **Red** — write a failing test in `tests/`:
   ```cpp
   #include <catch2/catch_test_macros.hpp>

   #include "math/vector.h"
   #include "test_helpers.h"

   TEST_CASE("a + b sums two vectors component by component") {
       requireVectorsEqual(Vector(3, 4, 0) + Vector(4, -3, 0), Vector(7, 1, 0));
   }
   ```
   A new test file must be added to `add_executable(raytracer_tests ...)` in `tests/CMakeLists.txt`.
2. Run `make test` and watch it fail.
3. **Green** — write the minimum code in `src/` to make it pass (new `.cpp` files go in
   `add_library(raytracer_core ...)` in `CMakeLists.txt`).
4. **Refactor** — clean up, `make test` stays green.

Run a single test: `./build/unix-debug/tests/raytracer_tests "a + b sums two vectors component by component"`.

## Project layout

```
.devcontainer/   dev container (Dockerfile + config)
src/             program code: main.cpp + one folder per concept (math/, ...)
tests/           Catch2 tests, same folders as src/
scenes/          scene files (JSON) and their models (OBJ)
docs/adr/        architecture decision records
docs/domain/     domain model
docs/discovery/  discovery report (milestone m0)
.github/         CI workflow, pull request and issue templates
```

## Contributing

Read [CONTRIBUTING.md](CONTRIBUTING.md) before opening a pull request. Every pull request is built
and tested by the CI ([.github/workflows/ci.yml](.github/workflows/ci.yml)) inside the same dev
container. Participation is covered by our [Code of Conduct](CODE_OF_CONDUCT.md).

## Licence

Licensed under the [Apache License 2.0](LICENSE).
