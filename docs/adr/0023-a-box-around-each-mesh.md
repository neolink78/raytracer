# 23. A box around each mesh, tested before its triangles

## Context

The client wants a frame in less than a minute ("1 minute is long for a frame rendering and 10 min
is too much", discovery report). The partner studio's first set (`scenes/set-1/set.json`, copied
from the RFC repository) is 1920 × 1080 pixels, with a monkey of 967 triangles and a cube of 12.

Measured by the maintainer with the Release build, on 8 December 2026:
`time ./build/unix-release/raytracer scenes/set-1/set.json` takes **1 min 36 s** (user 1 min 36 s).
The picture matches the client's render (`scenes/set-1/set.png`).

`Mesh::hit` tests every one of its triangles (ADR 0020). Every ray of the picture does it: the
camera's rays, the shadow rays (ADR 0018) and the reflected rays (ADR 0019). But the monkey covers
a small part of the picture: most rays pass far from it, and still test its 967 triangles.

Alternatives considered:

- **A box around each mesh** (an axis-aligned bounding box): a ray that misses the box misses
  every triangle in it, so they are not tested. Six planes and a few divisions per ray; about
  fifty lines. A ray that does hit the box still tests every triangle.
- **A hierarchy of boxes (BVH):** boxes inside boxes, down to a few triangles each; a ray that
  hits the monkey tests about log₂ 967 ≈ 10 boxes instead of 967 triangles. Much faster on big
  models, but several hundred lines (building the tree, choosing where to cut it), harder for the
  team to explain and to test.
- **Render the pixels on several threads:** does not reduce the work, it shares it out. The farm
  already shares the picture between workers (RFC part 04), and it is a separate decision.
- **Do nothing and wait for the farm:** the farm divides the time by the number of workers, but
  each worker would still waste most of its time on rays that pass far from the models.

## Decision

- A new class `Box` in `src/geometry/box.{h,cpp}` (ADR 0009: it is geometry): an axis-aligned box,
  given by its smallest and largest corners, or built around a list of points.
- `Box::isHitBy(ray)` says whether the ray meets the box in front of its origin, or starts inside
  it. It uses the "slab" method: on each axis, the ray is between the box's two planes from one t
  to another; the ray meets the box if these three intervals overlap. On an axis where the ray
  does not move (a direction component of 0), the ray is between the planes always or never.
- The box counts its faces as inside, like the triangle counts its edges (ADR 0014): a flat box,
  around a mesh lying in one plane, is still hit.
- `Triangle::corners()` gives the triangle's three corners, so that a mesh can build its box.
- `Mesh` builds its box around the corners of its triangles, once, when it is made. `Mesh::hit`
  tests the box first, and returns nothing at once if the ray misses it.
- `Box` is not a `Shape`: it gives no hit, no normal and no material, only yes or no.

## Status

Accepted

## Consequences

- The pictures do not change: the box only skips triangles that the ray could not hit. The tests of
  `Mesh` stay as they are and must still pass. The only possible difference is a ray that grazes
  exactly an edge of the box, where the box and the triangle may round differently: compare the
  set's picture before and after.
- Rays that hit the box still test every triangle: a model that fills the picture, or many models,
  will need a hierarchy (BVH), in a new ADR, measured the same way.
- Each mesh keeps six more numbers.
- Measured again after this change, the same way, on the same machine: **16 s** (1 min 36 s
  before), six times faster. The picture is the same file, byte for byte (`cmp`).
