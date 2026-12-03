# 13. Vector gets a cross product

## Context

The client wants triangles (milestone m2). Every way of intersecting a ray with a triangle needs a
direction perpendicular to two others: the triangle's normal is perpendicular to two of its edges,
and the Möller-Trumbore algorithm (ADR 0014) uses the same operation to solve its equations. The
cross product gives it: `a × b` is perpendicular to `a` and `b`, and its length is the area of the
parallelogram they span (zero when they are parallel).

`Vector` has `+`, `-`, scaling, `dot`, `length` and `normalised`, but no cross product.

Alternatives considered:

- **A free function `cross(a, b)`,** like the existing `operator*(double, Vector)`: reads like the
  maths, but `dot` is already a member, and two styles for two products would surprise the reader.
- **An operator** (`a ^ b` or `a % b`, as some libraries do): short, but C++ gives `^` a lower
  precedence than `+` and `==`, so `a ^ b + c` silently means `a ^ (b + c)`.
- **Compute the cross product inside `Triangle` only:** no change to `Vector`, but the formula
  would be hidden in one shape, tested only through it, and copied by the next shape (a box, a
  mesh) or by the camera when it gets an orientation.

## Decision

`Vector` gets a member `Vector cross(const Vector& other) const`, next to `dot`:

```
a × b = (a.y·b.z − a.z·b.y,  a.z·b.x − a.x·b.z,  a.x·b.y − a.y·b.x)
```

It is tested in `tests/math/test_vector.cpp` with values computed by hand: the unit axes
(x × y = z), the order (b × a = −(a × b)), parallel vectors (zero vector) and one vector with no
zero component.

The formula is the same in every coordinate system. Only its *picture* depends on handedness: in
our left-handed system (ADR 0010), x × y = z still holds, but the result follows the **left**-hand
rule. A comment on `cross` says so, because code copied from right-handed sources would otherwise
seem to give normals pointing the wrong way.

## Status

Accepted

## Consequences

- One tested place for the formula; `Triangle` and later shapes reuse it.
- `vector.h`, `vector.cpp` and `test_vector.cpp`, written in m1, change. This is the one change to
  an existing class that the milestone expects.
- The left-hand rule must be remembered when giving a triangle's corners in order (ADR 0014).
