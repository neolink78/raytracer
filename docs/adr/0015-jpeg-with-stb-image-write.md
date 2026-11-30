# 15. Save images as JPEG with stb_image_write

## Context

The client's screening room previews pictures with a tool that only opens JPEG. We already save PNG
with LodePNG (ADR 0011) behind our `ImageSaver` interface, but LodePNG does not write JPEG.

JPEG is lossy: it splits the picture into 8×8 blocks, keeps the low frequencies and averages the
colour of neighbouring pixels. Writing it by hand (colour conversion, discrete cosine transform,
quantisation, Huffman coding) is far beyond our scope, so we use a library.

Our criteria are those of ADR 0011: a licence compatible with Apache-2.0, nothing to install in
the dev container, fetchable by CMake `FetchContent`, an API the team can read, and maintenance.
We add one: **the test must read the file back** (milestone m2), so we also need a JPEG decoder,
at least in the tests.

Options considered:

- **stb_image_write** (from `nothings/stb`): already in our PNG comparison. One header, public
  domain or MIT. `stbi_write_jpg(path, width, height, 3, bytes, quality)` takes the same row-by-row
  RGB bytes that `PngSaver` already builds. The same repository has `stb_image.h`, which decodes
  JPEG for the test. C API (`void*`, an `int` as result), no releases (pinned to a commit), and it
  only writes baseline JPEG.
- **libjpeg-turbo:** the reference, fast and complete (progressive JPEG, all subsamplings). But a C
  API with many calls and `setjmp`/`longjmp` error handling, and it must be installed in the
  Dockerfile or built with CMake and NASM: a big dependency for 300 lines of use.
- **TooJpeg:** a small C++ JPEG writer (one `.cpp`, zlib licence), but it writes through a callback
  one byte at a time, has no decoder (we would still need one for the test) and is maintained by a
  single person.
- **jpeg-compressor (jpge/jpgd):** a writer and a decoder, public domain, two files each. Less used
  than stb, and it is not fetchable as a CMake project.
- **Keep PNG and convert outside the renderer** (ImageMagick in the `Makefile`): no code to write,
  but one more tool in the container, and the renderer still would not do what the client asks.

## Decision

- We save JPEG files with **stb_image_write**, fetched by CMake `FetchContent` from
  https://github.com/nothings/stb and pinned to commit `6b5799bae8a1fe3792691ef4b72ae26434c3e799`.
  It is header-only: CMake declares an `INTERFACE` library `stb` whose include directory is marked
  `SYSTEM`, so our warning flags do not apply to its code.
- A new class `JpegSaver : ImageSaver` in `src/output/jpeg_saver.{h,cpp}`. It defines
  `STB_IMAGE_WRITE_IMPLEMENTATION` (the only file that does), turns the `Image` into RGB bytes, and
  throws `std::runtime_error` when `stbi_write_jpg` returns 0, as the `ImageSaver` contract says.
- **Quality 90:** our test picture has smooth gradients (Lambert shading) where low qualities show
  blocks. The value is a constant in `jpeg_saver.cpp`; a constructor parameter can come when
  someone needs another quality.
- **Test:** `tests/output/test_jpeg_saver.cpp` saves a small image, reads it back with
  `stb_image.h` (only the test defines `STB_IMAGE_IMPLEMENTATION`), checks the width, the height and
  three channels, and checks the colours **within a tolerance**, because JPEG does not give back
  the exact bytes. The image is made of flat 16×16 blocks of one colour each, and the test reads
  the pixel at the centre of each block, so that the expected values are easy to compute by hand
  and the compression changes them very little. The blocks are 16×16, not 8×8: at quality 90 or
  less, stb_image_write stores colour at half resolution, so it compresses colour in 16×16 squares,
  and an 8×8 block would bleed into its neighbour.
- Only `src/output/` and the test of `JpegSaver` include stb, as with LodePNG.

## Status

Accepted

## Consequences

- One new class and one new test; no existing class changes (the promise of ADR 0011).
  `CMakeLists.txt` and `tests/CMakeLists.txt` change to fetch stb and list the new files.
- Nothing to install; the first configure downloads stb, so it needs internet access, like Catch2
  and LodePNG.
- Two image libraries for two formats. The byte conversion (`toByte`, the loop over pixels) will
  exist in both savers. We keep the duplication for now rather than change `PngSaver`; if a third
  format arrives, moving it to one helper will be worth it.
- stb_image_write also writes PNG; replacing LodePNG with it would remove a dependency, but it
  would change ADR 0011 and `PngSaver` for no gain asked by the client.
- JPEG loses detail and has no transparency; it is fine for previews, not as the master copy of a
  render.
- The pin is a commit hash: upgrades are manual. stb is maintained by a small team and its decoder
  has had security issues; we only decode our own files, in tests.
- MIT or public domain: no notice to keep in our documentation if we choose public domain.
