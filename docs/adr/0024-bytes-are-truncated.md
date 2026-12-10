# 24. A colour becomes a byte by clamping, scaling and truncating, as RFC part 02 says

## Context

Our savers turned each colour into a byte by clamping it to [0, 1], multiplying by 255 and
**rounding** to the nearest whole number (`std::lround`). No ADR chose rounding: it came with
`PngSaver` (ADR 0011), and `JpegSaver` copied it (ADR 0015). ADR 0019 already noticed that the
client's pictures seem to truncate, and listed it as a question for the RFC.

Section 2.3 of part 02 of the RFC (merged) now answers it: "Clamp it to the range 0 to 1 [...]
Scale it: multiply by 255. Truncate it: keep the whole part, and drop the fraction. Don't round."
`byte = floor(255 × min(max(c, 0), 1))`, separately for red, green and blue, with no gamma.

The evidence is the client's pictures: every sky pixel of `client/set-1/set.png` is
(114, 158, 216), which is the background (0.45, 0.62, 0.85) × 255 truncated. We wrote
(115, 158, 217). Part 07 will compare every group's tiles with the client's reference, so a
difference of 1 on most pixels is a difference we choose to keep, or not.

Alternatives considered:

- **Keep rounding:** a little more accurate on average, but against a rule of the RFC that every
  group follows, and 1 off the client on many pixels.
- **One `toByte` shared by both savers:** ADR 0015 (accepted) keeps the duplication until a third
  format arrives; the change is the same line in both.

## Decision

- Both savers compute each byte as `static_cast<unsigned char>(clamped * 255)`, where `clamped` is
  the colour clamped to [0, 1]. A cast of a positive number to an integer drops the fraction: it
  truncates, as the RFC says.
- The clamp stays where it is, once, on the pixel's final colour (ADR 0018): nothing clamps while
  the colour is computed.
- No gamma, as before.

## Status

Accepted

## Consequences

- Our PNG files have the client's bytes for the sky, and for the lit floor of ADR 0019:
  0.685 × 255 = 174.7 gives 174, as in `set.png`.
- Every byte is the same or 1 lower than before. A colour of 0.5 gives 127, not 128: the test of
  `PngSaver` changes its expected value, with the maintainer's agreement.
- Truncation shows tiny floating-point errors: `(0.1 + 0.7) × 255` gives 203.99999999999997, so 203,
  where `0.8 × 255` gives 204. Two renderers that add the same colours in a different order can
  differ by 1; part 07 of the RFC must allow it.
- JPEG is lossy: its test still checks colours within 10, so it cannot see the change. The PNG
  test checks the exact bytes, with the RFC's examples.
- The question of ADR 0019 on rounding is answered; its other questions for part 02 are still open.
