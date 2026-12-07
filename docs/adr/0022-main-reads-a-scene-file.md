# 22. The program renders a scene file; `make run SCENE=...` chooses it

## Context

The partner studio wants "scene files, so that moving a chair does not need a recompile". Until
now the scene, the camera and the size of the picture were written in `main.cpp` (ADR 0016).

The client's format (`client/set-1/` in the RFC repository) is one JSON file:

| Field | Meaning |
|---|---|
| `image` | `width` and `height` in pixels |
| `camera` | `eye`, `screenCentre`, `screenWidth` |
| `ambient`, `background` | the scene settings of ADR 0018 |
| `sun.direction` | the way the sunlight travels |
| `reflections` | how many times a ray may bounce (mirrors) |
| `objects` | each with a `type` (`sphere`, `plane` or `mesh`), a `name`, a `position`, a `material` (`colour`, `reflectivity`), and `radius`, `normal` or `obj` |

Vectors are `{ "x", "y", "z" }` and colours `{ "r", "g", "b" }`. The RFC has not yet said which
fields are optional, their defaults, or what to do with an unknown field.

Two checks asked by earlier ADRs:

- **Camera:** the client's camera has an eye, a screen centre and a screen width, exactly our
  `Camera`. It has no orientation and no field of view: `Camera` does not change.
- **Coordinates (ADR 0010):** the scene file uses our axes (x right, y up, z away from the eye):
  positions are read as they are. The axes of the OBJ models are a question for the ADR on meshes.

Alternatives considered:

- **Our own format, converted from the client's:** we could add what we need (a triangle, a
  version), but every set of the studio would need a conversion, and the farm will pass the
  client's files around.
- **The scene file chosen by an environment variable or a fixed name:** nothing to pass, but a
  hidden input; the farm's controller will be started with `SCENE=<file>`.

## Decision

- `loadSceneFile(path)` in `src/scenefile/scene_file.{h,cpp}` reads the client's format with
  nlohmann/json (ADR 0021) and gives a `SceneFile`: the picture's width and height, a `Camera` and
  a `Scene`. `readSceneFile(input)` does the same from a stream, for the tests.
- **Every field that we read is required:** `image`, `camera`, `ambient`, `background`,
  `sun.direction`, `objects`, and for each object `type`, `position`, `material.colour`, and
  `radius` (sphere) or `normal` (plane). A missing field, a wrong type or an unknown object `type`
  throws `std::runtime_error` naming the problem. Fields that we do not read are ignored.
- **Values that cannot make a picture are refused** the same way: a `width` or `height` that is
  not a whole number or is below 1, a `sun.direction` of (0, 0, 0), and a sphere's `radius` that is
  not above 0.
- **Not read yet**, because they wait for other decisions: `reflections` and
  `material.reflectivity` (mirrors, issue #7) and the `mesh` type with its `obj` file (models,
  issue #8). Until then a `mesh` is an unknown type, and it is refused.
- The scene stores the direction towards the sun: the opposite of `sun.direction`.
- The program takes the scene file as its only argument: `raytracer <scene file>`. Without it, it
  prints how to use it and fails. It renders at the size given by the file and still writes
  `image.jpg` (ADR 0016). An error (file not found, wrong file) is printed and the program fails.
- `make run` passes `SCENE`, by default `scenes/demo.json`, in the manner of `PRESET` (ADR 0004):
  `make run SCENE=<path to>/client/set-1/set.json`.
- **This replaces one point of ADR 0016:** the scene is no longer written in `main.cpp`. The rest
  of ADR 0016 stands (`image.jpg`, `PngSaver` kept).

## Status

Proposed

## Consequences

- Changing a set no longer needs a compile, and `main.cpp` no longer knows any shape (ADR 0008:
  it only builds the objects).
- `make run` keeps working with no argument, and uses the same `SCENE=` as the farm's
  `make controller SCENE=<file>` will.
- On Windows without the container, the CMake `run` target cannot receive `SCENE`: it renders
  `scenes/demo.json`, given as an absolute path by CMake.
- **The triangle of ADR 0016 is no longer in the picture of `make run`:** the client's format has
  no triangle type. It comes back as a model of one triangle when meshes are read. The client's
  set, which is made of meshes, cannot be rendered before that either.
- The client's set is not copied into our repository: its files have no licence of their own. It
  must be fetched from the RFC repository to be rendered.
- Being strict about missing fields will refuse files that the RFC later allows (optional fields
  with defaults); being lax about unknown fields may hide a typo. Both must follow the RFC's final
  version.
