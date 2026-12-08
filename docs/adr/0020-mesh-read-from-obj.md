# 20. A mesh is a Shape made of triangles, read from an OBJ file

## Context

The partner studio's set (milestone m3, `client/set-1/` in the RFC repository) is made of models
from its modelling software: `monkey.obj` (967 triangles) and `cube.obj` (6 squares). The scene
file places each model with a `position` and gives it one `material`. We can intersect one
triangle (ADR 0014), but not an object made of many, and we cannot read an OBJ file.

We read the client's files before deciding:

- Every file holds `#` comments and the lines `mtllib`, `o`, `s`, `usemtl`, `v` (a corner), `vt`
  (texture coordinates), `vn` (normals) and `f` (a face).
- Faces are written `f 47/1/1 3/2/1 45/3/1`: for each corner, the index of its `v`, its `vt` and
  its `vn`, counted from 1. No file uses negative indices. The OBJ format allows them
  (`f -3 -2 -1`: counted back from the last corner read); we do not support them, since the
  client's files have none.
- The monkey's and the sphere's faces are triangles; the cube's faces are squares (four corners).
- Each model is centred on its own origin. The scene file gives a `position` only: no scale and
  no rotation.
- For each of the 1059 faces, `(B − A) × (C − A)` (the normal `Triangle` computes, ADR 0014)
  points the same way as the face's `vn`, outwards. The files are already in our coordinate system
  (ADR 0010): the scene file's camera is ours (`eye`, `screenCentre`, `screenWidth`), and the
  monkey was "turned half a turn about y, to face the camera".
- The `.mtl` files do not give the colours of the set (the cube's says grey, the set wants it
  red): the material comes from the scene file.

Alternatives considered for the mesh:

- **Add each triangle to the `Scene` directly:** no new class, but the set's objects disappear:
  the scene can no longer say "the monkey", and a later speed-up (a box around each model, tested
  before its triangles) has nowhere to go.
- **A mesh that holds any shapes (`std::vector<std::unique_ptr<Shape>>`),** the full Composite
  pattern: a mesh could hold spheres or other meshes. Nobody asks for that, and each triangle
  would be a separate allocation, reached through a virtual call.
- **A mesh that holds triangles (`std::vector<Triangle>`):** the Composite idea (a mesh is a
  `Shape`, made of `Shape`s) limited to what an OBJ file contains.

Alternatives considered for reading OBJ:

- **A library such as tinyobjloader** (one header, MIT): reads every OBJ feature (materials,
  negative indices, concave polygons). It needs an ADR for a new tool and gives its own structures,
  which we would still copy into `Triangle`s; we use only two of its line types.
- **Our own reader:** about fifty lines for `v` and `f`, tested with OBJ text written by hand.

## Decision

- A new class `Mesh : Shape` in `src/geometry/mesh.{h,cpp}`, built from a `std::vector<Triangle>`.
  `hit` asks every triangle and returns the nearest hit, as `Scene::nearestHit` does for shapes. A
  mesh with no triangles is hit by nothing. `triangleCount()` says how many triangles it holds:
  the client asks for the number of triangles with the time of each render.
- A reader in a new folder `src/model/` (ADR 0009: an OBJ file is a model from the studio, not
  geometry): `obj_reader.{h,cpp}`, with two free functions:
  - `Mesh readObj(std::istream& in, const Vector& position, const Material& material)`, tested with
    `std::istringstream`, so the tests need no files;
  - `Mesh loadObj(const std::string& path, const Vector& position, const Material& material)`,
    which opens the file and calls `readObj`.
- What the reader keeps:
  - `v x y z`: a corner, moved by `position` (a translation only).
  - `f`: a face. Of each `v/vt/vn`, only the first number is read. A face of n corners becomes the
    triangles (1, k, k + 1) for k from 2 to n − 1 (a fan), in the file's order, so that every
    triangle keeps the face's outward normal.
  - Every other line (`#`, `mtllib`, `o`, `s`, `usemtl`, `vt`, `vn`, and any unknown keyword) is
    skipped. The `.mtl` files are not read.
- **Errors** throw `std::runtime_error` with the line number: a file that cannot be opened, a face
  with fewer than 3 corners, an index that is 0, negative (not supported, see Context) or beyond
  the corners read so far, or a number that cannot be read. A wrong file stops the render loudly instead of drawing a broken
  model.
- **Normals** are the ones `Triangle` computes. The `vn` lines are skipped: on the client's files
  they agree with ours, and smooth shading is not asked.
- **Material:** each `Triangle` keeps its own copy of the mesh's material, as today. Sharing one
  material per mesh (ADR 0014) depends on how `Hit` carries a material, decided with mirrors in
  ADR 0019.
- Tests in `tests/geometry/test_mesh.cpp` (the count of triangles, empty mesh, one triangle gives
  the same hit as that triangle, the nearest of two triangles whatever their order, a ray between
  them) and `tests/model/test_obj_reader.cpp` (one triangle, a face of n corners gives n − 2
  triangles, a square cut into two triangles, the position moves the corners, `v/vt/vn`, `v//vn`
  and `v/vt` faces, skipped lines, Windows line endings, each error, a file, a missing file), with
  values computed by hand.

## Status

Proposed

## Consequences

- No existing class changes: `Scene` takes a `std::unique_ptr<Shape>`, so a mesh is added like a
  sphere. `CMakeLists.txt` and `tests/CMakeLists.txt` list the new files.
- The scene file reader (issue #9) builds a mesh with one call: `loadObj(path, position,
  material)`. Paths in the scene file are relative to the scene file; resolving them is its job.
- No library and no new tool. But our reader handles only what the client's files contain: files
  from other tools may use negative indices (refused), concave faces (cut wrongly by the fan) or
  lines continued with `\` (refused or misread). We will meet them as errors, not as silent
  mistakes, except concave faces.
- No scale or rotation: if a later set needs them, the reader or the scene file will need a
  transform, in a new ADR.
- `Mesh::hit` tests every triangle. Set 1 at 1920 × 1080 is about two million primary rays times
  979 triangles, before shadows and reflections. We measure it first (`time make run`, as the client
  asks); a bounding box or a hierarchy (BVH) will be its own ADR.
- 979 copies of a material (three `double`s and what ADR 0019 adds) cost little memory today; it
  matters for bigger models.
