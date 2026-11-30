# 16. `make run` writes `image.jpg`, and the PNG saver stays

## Context

With `JpegSaver` (ADR 0015), `main.cpp` must choose which file the program writes. The client
asks that `make run` produces a JPEG of the scene, with a triangle visible. Until now, `make run`
writes `image.png`.

Alternatives considered:

- **Write both `image.png` and `image.jpg`:** the client gets its JPEG and we keep a lossless copy.
  But twice the saving time, two files to explain, and nobody asked for the PNG any more.
- **Choose the saver from the file extension** (a function `saverFor("image.jpg")`): ready for a
  command-line option later. But it is a new concept (a factory) for one call site, and the program
  has no options yet.
- **Delete `PngSaver` and LodePNG:** one dependency less. But PNG is our only lossless format, it is
  tested and it costs nothing to keep; deleting it changes files for no reason.
- **Write `image.jpg` only, keep `PngSaver` in the code.**

## Decision

- `main.cpp` saves the picture with `JpegSaver` to `image.jpg` at the project root, instead of
  `PngSaver` to `image.png`.
- `PngSaver`, LodePNG and their test stay unchanged; `main.cpp` simply stops using them.
- The scene in `main.cpp` keeps the red sphere on the grey floor and adds one triangle, beside the
  sphere and in front of it, with its corners given clockwise as seen from the eye (ADR 0014), so
  that it faces the eye and the sun lights it.
- `.gitignore` ignores `image.jpg`, as it ignores `image.png`.

## Status

Accepted

## Consequences

- `make run` does what the client asked; `main.cpp` is the place that chooses, as the `ImageSaver`
  interface intended.
- Files written in m1 that change: `main.cpp` (expected by the milestone) and `.gitignore` (one
  line, so that the rendered picture is not committed by mistake).
- The `README.md` still says `make run` writes `image.png`, and the domain model still says "PNG
  today". Fixing them is documentation, not design, but it adds two files to the m1→m2 diff. We
  propose to update them in a separate commit that says why.
- `PngSaver` is now code that the program does not use. It is still tested, and it is the natural
  choice for a lossless master copy or a command-line option later.
