# 25. Scene files and OBJ models follow part 01 of the RFC

## Context

ADR 0022 read the client's scene format before the RFC said anything about it, and left two
points to "the RFC's final version": missing fields, and unknown fields. Part 01 of the RFC
("Scene format") is now merged. It answers them, and asks for more than our reader does:

| Rule of part 01 | Our reader (ADR 0022, ADR 0020) |
|---|---|
| A field the reader doesn't know MUST be refused, at any level | ignored |
| A field that appears twice in an object MUST be refused | nlohmann/json keeps the last copy, without a word |
| `version`, optional, `"MAJOR.MINOR"`, `"1.0"` when missing: refuse an unknown major; in a file of a higher minor, ignore unknown fields and warn | not read |
| A colour component outside 0 to 1 MUST be refused, not clamped | not checked |
| `ambient` from 0 to 1, `screenWidth` above 0, `screenCentre` not equal to `eye`, a camera that does not look straight up or down | not checked |
| An integer field holds a whole number; every number is a double | `4.0` refused as "not a whole number" |
| `name` is optional, a string | ignored, of any kind |
| `obj` is relative, with `/`; an absolute path or a `..` folder MUST be refused | followed as it is |
| OBJ: a negative index counts back from the last vertex read | refused (ADR 0020) |

"Refuse" means: the render does not start, and the reader says which field is wrong and why.

Alternatives considered:

- **Check the file with the RFC's JSON Schema** (`01-scene-format.schema.json`): it needs a schema
  validator, a new library and so a new ADR, and the RFC says the schema is informative and cannot
  check everything (repeated fields, camera, missing model). We would still need our own checks.
- **nlohmann/json's SAX interface to find repeated fields:** it would work, but means writing a
  class with a dozen methods. The parser callback that `json::parse` already takes sees every key
  as it is read: a list of the keys seen in each open object is enough.
- **Keep ignoring unknown fields:** shorter, but against a MUST of the RFC, and a typo such as
  `"raduis"` would silently change the picture.

## Decision

- `readSceneFile` follows every rule of part 01 listed above. Each object is checked against the
  list of fields it may hold:
  - the file: `version`, `image`, `camera`, `reflections`, `ambient`, `background`, `sun`, `objects`;
  - `image`: `width`, `height`; `camera`: `eye`, `screenCentre`, `screenWidth`; `sun`: `direction`;
  - a vector: `x`, `y`, `z`; a colour: `r`, `g`, `b`; a material: `colour`, `reflectivity`;
  - an object: `type`, `name`, `position`, `material`, and `radius` (sphere), `normal` (plane) or
    `obj` (mesh).
- **Repeated fields** are found while parsing, with the callback of `json::parse`: each object
  that opens gets a list of its keys, and a key already in the list throws.
- **Versions:** a missing `version` is `"1.0"`. A version that is not a string of the form
  `"MAJOR.MINOR"` (digits, a dot, digits), or whose major is not 1, is refused. In a file of major
  1 and minor above 0, an unknown field is ignored, and a warning names it.
- `SceneFile` gains `warnings`, a list of messages. `main` prints each one, and renders anyway.
- **This replaces two points of accepted ADRs:**
  - ADR 0022: "Fields that we do not read (`name`, and any other) are ignored." `name` is still
    ignored; any other unknown field is refused.
  - ADR 0020: a negative index is no longer refused: `-1` is the last vertex read so far, `-2` the
    one before. An index that names no vertex is still refused.
- The rest of ADRs 0020 and 0022 stands. Unknown OBJ lines are still skipped without a warning:
  part 01 says SHOULD, not MUST.

## Status

Proposed

## Consequences

- The client's `set-1/set.json` and our `scenes/` files are still accepted: they hold only known
  fields, in range.
- A typo in a scene file stops the render with the field's name, instead of a wrong picture.
- The test "fields that we do not read are ignored" is turned round, with the maintainer's
  agreement: an unknown field is refused. So is the test of ADR 0020 that refused negative
  indices: they are read.
- The tests of missing fields used a field we did not read, `"nothing"`, to stand in for the
  missing one. It is now refused for another reason: the tests leave the field out instead.
- The checks follow a Draft of the RFC: if part 01 changes, this ADR and the tests change with it.
- The controller of the farm (RFC part 03 and later) will use the same reader: a refused scene
  stops it before it accepts any worker, as part 01 asks.
