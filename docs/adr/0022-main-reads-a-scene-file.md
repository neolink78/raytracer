# 22. The program renders a scene file; `make run SCENE=...` chooses it

## Context

The partner studio wants "scene files, so that moving a chair does not need a recompile". Until
now the scene, the camera and the size of the picture were written in `main.cpp` (ADR 0016).

The client's format (`client/set-1/set.json` in the RFC repository) is one JSON file:

| Field | Meaning |
|---|---|
| `image` | `width` and `height` in pixels |
| `camera` | `eye`, `screenCentre`, `screenWidth` |
| `reflections` | how many times a ray may bounce (ADR 0019) |
| `ambient`, `background` | the scene settings of ADR 0018 |
| `sun.direction` | the way the sunlight travels |
| `objects` | each with a `type` (`sphere`, `plane` or `mesh`), a `name`, a `position`, a `material` (`colour`, `reflectivity`), and `radius` (sphere), `normal` (plane) or `obj` (mesh) |

Vectors are `{ "x", "y", "z" }` and colours `{ "r", "g", "b" }`. The `obj` of a mesh is the path
of an OBJ file (`models/monkey.obj`), written from the folder of the scene file. The client's file
gives every field, even a `reflectivity` of 0. The RFC has not yet said which fields are optional,
their defaults, or what to do with an unknown field.

Two checks asked by earlier ADRs:

- **Camera:** the client's camera has an eye, a screen centre and a screen width, exactly our
  `Camera`. It has no orientation and no field of view: `Camera` does not change.
- **Coordinates (ADR 0010):** the scene file uses our axes (x right, y up, z away from the eye):
  positions are read as they are. The OBJ models are in the same axes (ADR 0020).

Alternatives considered:

- **Our own format, converted from the client's:** we could add what we need (a triangle, a
  version), but every set of the studio would need a conversion, and the farm will pass the
  client's files around.
- **The scene file chosen by an environment variable or a fixed name:** nothing to pass, but a
  hidden input; the farm's controller will be started with `SCENE=<file>`.
- **Defaults for missing fields** (`reflections` and `reflectivity` at 0, as `Scene` and
  `Material` do in the code): shorter files, but a misspelt field would silently take its default.
  The client's file writes them all.

## Decision

- `loadSceneFile(path)` in `src/scenefile/scene_file.{h,cpp}` reads the client's format with
  nlohmann/json (ADR 0021) and gives a `SceneFile`: the picture's width and height, a `Camera` and
  a `Scene`. `readSceneFile(input, folder)` does the same from a stream, for the tests; `folder` is
  the folder of the scene file.
- **Every field that we read is required:** `image`, `camera`, `reflections`, `ambient`,
  `background`, `sun.direction`, `objects`, and for each object `type`, `position`,
  `material.colour`, `material.reflectivity`, and `radius` (sphere), `normal` (plane) or `obj`
  (mesh). A missing field, a value of the wrong kind or an unknown object `type` throws
  `std::runtime_error` naming the problem. Fields that we do not read (`name`, and any other) are
  ignored.
- **Values that cannot make a picture are refused** the same way: a `width` or `height` that is
  not a whole number or is below 1, `objects` that is not a list, `reflections` that is not a
  whole number or is below 0, a `reflectivity` outside 0 to 1 (ADR 0019), a `sun.direction` or a
  plane's `normal` of (0, 0, 0), and a sphere's `radius` that is not above 0.
- **A mesh** is read with `loadObj(path, position, material)` (ADR 0020). Its `obj` path is
  followed from the folder of the scene file, not from the folder the program is started in: a set
  can be moved or rendered from anywhere. An OBJ file that is missing or wrong stops the reading
  with the OBJ reader's error.
- The scene stores the direction towards the sun: the opposite of `sun.direction` (ADR 0018).
- The program takes the scene file as its only argument: `raytracer <scene file>`. Without it, it
  prints how to use it and fails. It renders at the size given by the file and still writes
  `image.jpg` (ADR 0016). An error (file not found, wrong file) is printed and the program fails.
- `make run` passes `SCENE`, by default `scenes/demo.json`, in the manner of `PRESET` (ADR 0004):
  `make run SCENE=<path to>/client/set-1/set.json`.
- `scenes/demo.json` is the scene that was in `main.cpp`, with the polished floor of ADR 0019. Its
  triangle is a model of one triangle, `scenes/models/triangle.obj`.
- **This replaces one point of ADR 0016:** the scene is no longer written in `main.cpp`. The rest
  of ADR 0016 stands (`image.jpg`, `PngSaver` kept).

## Status

Accepted

## Consequences

- Changing a set no longer needs a compile, and `main.cpp` no longer knows any shape (ADR 0008:
  it only builds the objects).
- `make run` keeps working with no argument, and uses the same `SCENE=` as the farm's
  `make controller SCENE=<file>` will.
- On Windows without the container, the CMake `run` target cannot receive `SCENE`: it renders
  `scenes/demo.json`, given as an absolute path by CMake.
- The client's set can be rendered: `make run SCENE=<path to>/client/set-1/set.json`. It is not
  copied into our repository: its files have no licence of their own. It must be fetched from the
  RFC repository.
- The client's format has no triangle type: a single triangle is now a model of one triangle.
- Being strict about missing fields will refuse files that the RFC later allows (optional fields
  with defaults); being lax about unknown fields may hide a typo. Both must follow the RFC's final
  version (issue #1 of the RFC leans towards refusing unknown fields).
- The reader of scene files knows the reader of OBJ files: `scenefile/` depends on `model/`.
