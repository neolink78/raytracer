# 21. The program renders a scene file; `make run SCENE=...` chooses it

## Context

The partner studio wants "scene files, so that moving a chair does not need a recompile". Until
now the scene, the camera and the size of the picture were written in `main.cpp` (ADR 0016).

The client's format (`client/set-1/` in the RFC repository) is one JSON file:

| Field | Meaning |
|---|---|
| `image` | `width` and `height` in pixels |
| `camera` | `eye`, `screenCentre`, `screenWidth`: exactly our `Camera` |
| `reflections`, `ambient`, `background` | the scene settings of ADR 0017 and ADR 0018 |
| `sun.direction` | the way the sunlight travels |
| `objects` | each with a `type` (`sphere`, `plane` or `mesh`), a `name`, a `position`, a `material` (`colour`, `reflectivity`), and `radius`, `normal` or `obj` |

Vectors are `{ "x", "y", "z" }` and colours `{ "r", "g", "b" }`. The RFC has not yet said which
fields are optional, their defaults, or what to do with an unknown field.

Alternatives considered:

- **Our own format, converted from the client's:** we could add what we need (a triangle, a
  version), but every set of the studio would need a conversion, and the farm will pass the
  client's files around.
- **The scene file chosen by an environment variable or a fixed name:** nothing to pass, but a
  hidden input; the farm's controller will be started with `SCENE=<file>`.

## Decision

- `loadSceneFile(path)` in `src/scenefile/scene_file.{h,cpp}` reads the client's format with
  nlohmann/json (ADR 0020) and gives a `SceneFile`: the picture's width and height, a `Camera` and
  a `Scene`. `readSceneFile(input, folder)` does the same from a stream, for the tests.
- **Every field of the table is required**, except `name`, which we do not use. A missing field,
  a wrong type or an unknown object `type` throws `std::runtime_error` naming the problem. Fields
  we do not know are ignored.
- The scene stores the direction towards the sun: the opposite of `sun.direction`.
- A mesh's `obj` path is **relative to the folder of the scene file**, as in the client's set
  (`models/monkey.obj` beside `set.json`). The model is read by `loadObj` (ADR 0019).
- The program takes the scene file as its only argument: `raytracer <scene file>`. Without it, it
  prints how to use it and fails. It renders at the size given by the file and still writes
  `image.jpg` (ADR 0016), then prints the size and the rendering time.
- `make run` passes `SCENE`, by default `scenes/demo.json`: our m2 picture (the red ball, the grey
  floor, the blue triangle now as a one-triangle model in `scenes/models/triangle.obj`), with the
  sky, the ambient light, shadows and a polished floor. The client's set is rendered with
  `make run SCENE=<path to>/client/set-1/set.json`.
- This replaces one point of ADR 0016: the scene is no longer written in `main.cpp`. The rest of
  ADR 0016 stands (`image.jpg`, `PngSaver` kept).

## Status

Proposed

## Consequences

- Changing a set no longer needs a compile, and `main.cpp` no longer knows any shape.
- `make run` keeps working with no argument, and uses the same `SCENE=` as the farm's
  `make controller SCENE=<file>` will.
- On Windows without the container, the CMake `run` target has no scene to pass any more: it
  renders `scenes/demo.json`, given as an absolute path by CMake.
- A lone triangle cannot be written in a scene file: the client's format has no such type, so it
  becomes a model of one triangle.
- The client's set is not copied into our repository: its files have no licence of their own. It
  must be fetched from the RFC repository to be rendered.
- Being strict about missing fields will refuse files that the RFC later allows (optional fields
  with defaults); being lax about unknown fields may hide a typo. Both must follow the RFC's final
  version.
