# 19. Mirrors: a reflectivity on `Material`, and `trace` follows the bounce

## Context

In the partner studio's set, "some surfaces are mirrors": a teal ball "polished like metal" and a
floor where "everything shows in it, faintly". The request says: "A ray that hits a mirror carries
on in a new direction, and what it sees becomes part of the mirror's colour."

The scene file gives every material a `colour` and a `reflectivity`, "from 0, not polished at all,
to 1, a perfect mirror" (ball 0.6, floor 0.3, the others 0), and the scene a number of
`reflections`: "how many times a ray may bounce off a polished surface" (4).

ADR 0012 expected that a second kind of material (mirror, glass) would need a `Material`
interface. But the client's format has only one kind of material: a colour, more or less polished.

The rendering rules of the RFC are not written yet, and the format does not say how a surface mixes
its own colour with what it reflects. We compared the candidates with the client's render
(`client/set-1/set.png`), on the lit floor (colour 0.5, reflectivity 0.3, N·L = 0.7606, ambient
0.1) where its reflection sees the sky (0.45, 0.62, 0.85). The client's picture has the bytes
(144, 157, 174) there:

- **Add: own + reflectivity × reflected**: 0.5 × (0.1 + 0.7606) + 0.3 × sky = (0.565, 0.616,
  0.685). Our savers round to the nearest byte and give (144, 157, 175): within 1 of the client.
  Truncated, as the client seems to do, it gives (144, 157, 174) exactly.
- **Blend: (1 − reflectivity) × own + reflectivity × reflected** (as in Scratchapixel): never
  brighter than 1, but it gives (111, 124, 141).
- **Tint the reflection with the surface's colour** (the "Metal" of *Ray Tracing in One Weekend*):
  0.5 × 0.3 × sky is far too dark.

For the interface, alternatives considered:

- **A `Material` interface with `Matte` and `Mirror` classes** (as ADR 0012 expected): a ball with
  reflectivity 0.6 is neither class, and the scene file reader would have to choose one.
- **A reflectivity on `Hit` or on the shape**: the client's file puts it in the material, next to
  the colour.

## Decision

- `Material` stays one concrete class and gains a reflectivity: `Material(colour, reflectivity)`,
  0 by default, so every existing material stays matte. This departs from a consequence of
  ADR 0012 (accepted), which expected an interface for a second kind of material: the maintainer
  must agree to it. The decision of ADR 0012 itself, a shape *has a* material, does not change.
- `Hit` keeps its `Material` by value, as before: with no subclasses, nothing is sliced.
- A mesh (#12) gives the same `Material` to all its triangles, so it gets the reflectivity with no
  change: the scene file reader (#11) reads `reflectivity` and passes it to this constructor.
- `Vector::reflected(normal)` gives the direction after the bounce: **R = D − 2 (D·N) N**, for a
  unit normal N. The part of D that goes into the surface is turned back; the part along the
  surface is kept.
- `Scene` holds how many times a ray may bounce (`setReflections`, 0 by default, so a scene behaves
  as before).
- `trace` computes: **colour = own colour + reflectivity × colour seen by the reflected ray**. The
  own colour is the one of ADR 0018 (ambient, sun, shadow).
- The reflected ray is traced like any other ray, by the same function calling itself: a reflection
  shows shadows, the sky, and other mirrors. Each bounce uses up one of the scene's reflections. A
  ray that may not bounce any more gets the surface's own colour only.
- The reflected ray starts 0.000001 along the normal, like the shadow ray (ADR 0018), with the same
  function. The normal has already been turned towards the incoming ray, so the start is always on
  the side the ray bounces to, even for a surface seen from behind.

## Status

Accepted

## Consequences

- No new class: shapes, `Hit`, and the tests before mirrors do not change (reflectivity 0 and no
  bounce give the old colours).
- `trace` now calls itself. Each bounce costs as much as a first ray plus its shadow ray; with 4
  reflections and two mirrors facing each other, a pixel can cost 5 times more.
- The sum can be above 1: the savers already keep each colour within 0 and 1 (ADR 0018).
- These rules come from one picture, not from a specification. They are questions for part 02 of
  the RFC ("Rendering rules"); if it decides otherwise, this ADR must be replaced:
  - How does a surface mix its own colour with what it reflects (add, blend, tint)?
  - Does `reflections: 4` count the bounces after the camera's ray (our reading), or every ray?
  - What does a ray that may not bounce any more see: the surface's own colour (our reading),
    black, or the background?
  - Where does a reflected ray start: how far off the surface, along the normal or the direction?
  - Are colours clamped to [0, 1], and are bytes rounded or truncated? (On the floor, 0.685 × 255
    = 174.7: we give 175, the client's picture has 174, so it seems to truncate.)
