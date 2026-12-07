# 19. A model is a `Mesh` of triangles, read from an OBJ file by our own reader

## Context

Partner studios model everything as triangle meshes, exported from their modelling software as
OBJ files. The first set has a monkey's head (967 triangles) and a cube (6 squares), each "centred
on its own origin" and placed in the set by a `position`, with one material for the whole object.

Two questions: how a model of many triangles fits beside `Sphere`, `Plane` and `Triangle`, and how
we read the file.

OBJ is a text format, one statement per line. The client's files use `v` (a corner), `vt` (a
texture coordinate), `vn` (a normal), `f` (a face, written `v`, `v/vt`, `v//vn` or `v/vt/vn`, with
numbers starting at 1), and `o`, `s`, `mtllib`, `usemtl` and `#` comments.

Alternatives considered for the shape:

- **Add every triangle of the model to the scene:** no new class. But the model disappears: the
  scene cannot say "the monkey", and nothing can later be done per model (a bounding box, moving
  it, one shared material).
- **A `Mesh` that is a `Shape` and holds triangles** (the Composite pattern): the scene and `trace`
  treat one model like one sphere.

Alternatives considered for the reader:

- **tinyobjloader** (MIT, one header): reads all of OBJ and MTL. But it is one more dependency to
  fetch, pin and explain, and we need two kinds of lines out of it.
- **Assimp:** reads forty formats; far too large.
- **Our own reader:** about sixty lines for `v` and `f`, tested with small models written in the
  tests.

## Decision

- `Mesh : Shape` in `src/geometry/mesh.{h,cpp}` holds a `std::vector<Triangle>`. Its `hit` asks
  every triangle and returns the nearest hit, as `Scene::nearestHit` does for shapes.
  `triangleCount()` says how many triangles it holds.
- `readObj(input, position, material)` in `src/model/obj_reader.{h,cpp}` reads a stream and gives a
  `Mesh`; `loadObj(path, position, material)` opens the file first. Both throw
  `std::runtime_error` with the line number when the file is wrong.
- **What we read:** `v x y z` and `f`. From each corner of a face we keep the first number only
  (the corner); texture coordinates and normals are skipped.
- **What we skip:** every other line (`vt`, `vn`, `o`, `g`, `s`, `mtllib`, `usemtl`, comments,
  empty lines), without an error. The `.mtl` file is not read: the material comes from the scene
  file.
- **What we refuse:** a face with fewer than three corners, a corner number that is not a number,
  that is 0 or that is beyond the corners read so far. Negative (relative) numbers are refused too:
  the client's files do not use them.
- **Faces with more than three corners** are cut into a fan of triangles from the first corner:
  (1, 2, 3), (1, 3, 4), … A square gives two triangles. This is right for convex faces.
- **`position`** is added to every corner when the model is read. No rotation, no scale.
- **Axes:** x, y and z are used as written, without flipping z. The client's models are exported
  for its own render in the same axes (the monkey's file says it was turned to face the camera).
- **Which side is the front:** we keep the order of the corners as written. With the cross product
  of ADR 0013, `(B − A) × (C − A)` then points out of the client's models (checked by hand on the
  cube's top face, which gives (0, 1, 0)).
- Every triangle of a mesh has the mesh's material; a triangle's normal is flat (ADR 0014).

## Status

Proposed

## Consequences

- The scene, `trace` and `Triangle` do not change. A model is added like a sphere.
- No new dependency.
- A ray is tested against every triangle of every mesh: the monkey costs 967 tests per ray, also
  for rays that pass far from it. A bounding box per mesh, or a tree, is the next step when the
  rendering time hurts; `Mesh` is the place for it.
- Each triangle stores its own copy of the material (ADR 0014 already noted it).
- Models look faceted: the `vn` normals that would smooth them are skipped.
- A concave face would be cut wrongly; a model with negative numbers is refused. Both can be added
  when a studio sends such a file.
- A model exported in other axes (z up, or right-handed with z towards the viewer) will come out
  mirrored or lying down: the RFC must say which axes a scene file uses.
