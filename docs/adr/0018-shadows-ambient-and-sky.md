# 18. Shadows with a ray towards the sun, an ambient light and a sky

## Context

In the partner studio's set, "every object casts a shadow", "where the sun doesn't reach, things
are dark, but not black", and above the horizon there is "a clear, light blue sky". The scene file
has three fields for this: `sun.direction` ("which way the sunlight travels"), `ambient` ("how much
of its colour a surface keeps where the sun doesn't reach it") and `background` ("the colour where
there's nothing").

Until now `trace` returned black for a miss and Lambert's law for a hit (ADR 0008, ADR 0012),
without looking for anything between the point and the sun.

The words do not say what the ambient light does where the sun *does* shine. We measured the
client's render (`client/set-1/set.png`), with ambient 0.1:

- floor in the sun (N·L = 0.7606): its own colour is 0.5 × 0.8606, so **ambient + N·L**;
- floor in a shadow, and the dark side of the monkey: colour × 0.1, so **ambient only**.

Alternatives considered:

- **The scene answers "is this point in the sun?"** (`Scene::isLit(point)`): readable, but the
  scene would then know about starting offsets, which is a rendering rule.
- **t > epsilon in every shape**, against the acne: it changes the contract of `Shape`, and every
  shape must agree on the same epsilon.
- **Shifting along the direction to the sun**: it works where the sun is high, but near grazing
  light the shifted point stays very close to the surface.
- **Ambient replaces the sun only in shadow** (`max(ambient, N·L)`), or scales it
  (`ambient + (1 − ambient) × N·L`): neither gives the client's bytes.

## Decision

- `Scene` holds the ambient light (`setAmbient`, 0 by default) and the background colour
  (`setBackground`, black by default). With the defaults, a scene behaves as in m2.
- A ray that hits nothing gets the background colour.
- For a hit, `trace` sends a **shadow ray** from the point towards the sun. The point is in shadow
  when the ray hits any shape: the sun is infinitely far, so every hit is in
  between.
- Own colour of the surface: **(ambient + N·L) × colour** in the sun, **ambient × colour** in
  shadow or when the surface faces away from the sun (N·L ≤ 0; no shadow ray is sent then).
  `Material::shade` still computes the N·L part.
- The shadow ray starts 0.000001 along the surface's normal, so that it does not hit the surface
  it leaves (shadow acne). The shift is made once, in `trace`, for every shape: this is the single
  decision for every shape that ADR 0014 asked for. Shapes keep their contract, a hit has t > 0.
  A reflected ray can start the same way.
- Before shading, `trace` turns the hit's normal towards the ray's origin when it points away
  (normal · direction > 0): a plane or a triangle seen from behind has the side we see.
- `Material::shade` keeps its signature (ADR 0012), and `trace` stays a free function (ADR 0008).
- The scene still stores the direction *towards* the sun. The scene file gives the direction the
  light *travels*: its reader will take the opposite.

## Status

Accepted

## Consequences

- Every hit costs one more ray through the whole scene: about twice the rendering time.
- Ambient + N·L can be above 1 where the surface faces the sun: the savers keep each colour
  within 0 and 1 before making bytes.
- A plane or a triangle seen from behind is lit like its front: its normal is turned towards the
  viewer before shading, so that N·L and the shadow ray use the side we see.
- Shadows have hard edges: the sun is a direction, not a disc.
- The rules come from the client's picture: part 02 of the RFC may decide otherwise.
