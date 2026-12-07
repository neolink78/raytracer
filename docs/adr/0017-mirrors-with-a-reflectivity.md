# 17. A polished surface: one `Material` with a reflectivity

## Context

The partner studio's first set has polished surfaces: a teal ball "polished like metal" and a floor
where "everything shows, faintly". Its scene file gives every material a `colour` and a
`reflectivity`, "from 0, not polished at all, to 1, a perfect mirror", and the scene a number of
`reflections`: "how many times a ray may bounce off a polished surface".

ADR 0012 expected that a second kind of material (mirror, glass) would need a `Material` interface.
The client's format does not describe kinds of materials: every material has the same two fields.

The format does not say how a surface mixes its own colour with what it reflects. The RFC will
decide; until then we measured the client's render (`client/set-1/set.png`). On the lit floor
(colour 0.5, reflectivity 0.3) under the sky (0.45, 0.62, 0.85) the picture has the bytes
(144, 157, 174), which is `0.5 × (0.1 + 0.7606) + 0.3 × sky`: the reflection is **added** to the
surface's own colour.

Alternatives considered:

- **A `Material` interface with `Matte` and `Mirror` classes** (as ADR 0012 expected): one class per
  behaviour. But the client's materials are all "a colour, more or less polished"; a ball with
  reflectivity 0.6 is neither class, and the scene loader would have to choose one.
- **Blend: `(1 − reflectivity) × own + reflectivity × reflected`** (as in Scratchapixel): never
  brighter than 1, but it gives (111, 124, 142) on the floor, not the client's picture.
- **Tint the reflection with the surface's colour** (the "Metal" of *Ray Tracing in One Weekend*):
  it gives a reflection far too dark on the floor.

## Decision

- `Material` stays one concrete class and gains a reflectivity: `Material(colour, reflectivity)`,
  0 by default, so existing materials are not polished.
- `Vector::reflected(normal)` gives the direction after the bounce: `D − 2 (D·N) N`. The formula
  gives the same result whichever side the normal points to.
- `trace` computes: **colour = own colour + reflectivity × colour seen by the reflected ray**. The
  own colour is the shaded colour of ADR 0018.
- The reflected ray is traced like any other ray, so reflections show shadows and other mirrors.
  The scene holds the maximum number of bounces (`Scene::setReflections`, 0 by default). A ray
  that may not bounce any more gets the surface's own colour only: the reflection adds nothing.
- The reflected ray starts a little away from the surface, **0.000001 along its own direction**,
  so that it does not hit the surface it leaves. We move along the direction, not along the normal,
  because our normals are never flipped towards the ray (ADR 0014): seen from behind, the normal
  would push the start through the surface.
- The sum can be above 1. `Colour` and `Image` keep the value; the image savers clamp each of red,
  green and blue to [0, 1] before turning it into a byte.

## Status

Proposed

## Consequences

- No new class: shapes, `Hit` and the tests of m1 and m2 do not change (reflectivity 0 and no
  bounce give the old picture).
- `trace` now calls itself. Each bounce costs as much as a first ray, and the cost grows with
  `reflections`.
- Colours are no longer always within [0, 1] inside the renderer; only the savers guarantee it.
- The 0.000001 is a magic number chosen for sets a few units wide. On a very large or very small
  set it may show speckles (too small) or detach reflections (too large).
- A material that is not "a colour, more or less polished" (glass, a texture) will still need the
  interface that ADR 0012 expected.
- With these rules and those of ADR 0018, our render of the client's set is within 1 of the
  client's picture on every byte of every pixel (1920 × 1080).
- These rules come from one picture, not from a specification. If the RFC decides otherwise (mix,
  the colour of a ray that runs out, where the ray starts, clamping), this ADR must be replaced.
- The difference of 1 that remains is the rounding: our savers round to the nearest byte, and the
  client's picture is truncated (0.45 gives 114, not 115). We did not change it: it is a question
  for the RFC.
