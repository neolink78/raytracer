# 14. A triangle is a new Shape, intersected with Möller-Trumbore

## Context

Partner studios model everything as triangle meshes. For now the renderer must draw one triangle,
described by the client as "three corners and a material, like any other shape". Later, meshes
will bring thousands of triangles per object, so the intersection will run very often.

`Shape` (one `hit(ray)` method, returning a `Hit` with t > 0 and a unit normal) and ADR 0012 (a
shape *has a* material) already tell us *where* the triangle goes. This ADR decides *how* it finds
the hit, and what its normal is.

Alternatives considered for the intersection:

- **Geometric solution:** intersect the ray with the triangle's plane, then check that the point
  is inside with three "inside-outside" tests (one cross product and one dot product per edge).
  Easy to picture, and it reuses the reasoning of `Plane`. But it computes the hit point before
  knowing whether it is inside, needs the normal stored or recomputed, and does more work per ray.
- **Reuse `Plane` inside `Triangle`** (composition): call `Plane::hit`, then run the inside test.
  No duplicated plane maths, but it ties the triangle to the plane's choices (exact `== 0` test,
  stored material) and builds a full `Hit` that is often thrown away.
- **Möller-Trumbore (1997):** solves O + t·D = A + u·(B − A) + v·(C − A) directly for t and the
  barycentric coordinates u, v, with Cramer's rule. Two cross products and a few dot products, no
  plane stored, and u, v come for free (useful later for smooth normals and textures on meshes).
  Harder to read: the code is a formula, not a picture.

## Decision

- A new class `Triangle : Shape` in `src/geometry/triangle.{h,cpp}`, built from three corners and a
  material: `Triangle(const Vector& a, const Vector& b, const Vector& c, const Material& material)`.
- `hit` uses **Möller-Trumbore**, with a comment linking the derivation (Scratchapixel) and naming
  each step, so the formula stays readable.
- **Misses:** the ray is parallel to the triangle (determinant exactly 0, as `Plane` does), u < 0,
  v < 0, u + v > 1, or t ≤ 0 (behind or at the origin, as the `Shape` contract says).
- **Edges count as inside** (u = 0, v = 0 or u + v = 1 is a hit): when meshes arrive, a ray through
  an edge shared by two triangles hits at least one of them, so no holes appear between them.
- **Normal:** `(B − A) × (C − A)`, normalised, computed once in the constructor. The order of the
  corners chooses the front side: corners given **clockwise as seen from the eye** give a normal
  pointing towards the eye (left-handed system, ADR 0010 and ADR 0013). Like `Plane`, the normal is
  never flipped towards the ray.
- Tests in `tests/geometry/test_triangle.cpp`, with values computed by hand: a hit (t, point,
  normal and material), a miss beside the triangle, a triangle behind the ray, a ray parallel to it,
  and a ray through an edge.

## Status

Accepted

## Consequences

- No existing class changes: `Scene` takes a `std::unique_ptr<Shape>`, so a triangle is added like a
  sphere. Only `CMakeLists.txt` and `tests/CMakeLists.txt` list the new files, and `main.cpp` puts
  one in the scene.
- The hit test is fast and gives u, v, a good base for meshes.
- A triangle seen from behind gets a normal pointing away from the sun, so Lambert's law
  (max(0, N·L)) paints it black. Scene authors must give corners in the right order; mesh files
  usually agree on one order, which we will have to check when we import them. Flipping the normal
  towards the ray (double-sided triangles) remains possible in a new ADR.
- Like `Plane`, the exact `== 0` test lets nearly parallel rays through with a huge t or u, v far
  outside [0, 1]; they are rejected by the u, v tests. If acne or speckles appear on meshes, we
  will need a small epsilon, for every shape at once.
- `Triangle` stores a material per triangle. For meshes of thousands of triangles, sharing one
  material per mesh will be worth a new ADR.
