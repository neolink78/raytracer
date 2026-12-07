# 21. Read JSON with nlohmann/json

## Context

The partner studio describes its sets in scene files written in JSON (`set.json`): objects in
objects, arrays, numbers and strings. Reading JSON by hand means writing a parser for nested
values, escapes and numbers, with good error messages: we use a library.

Our criteria are those of ADR 0011 and ADR 0015: a licence compatible with Apache-2.0, nothing to
install in the dev container, fetchable by CMake `FetchContent` and pinned, compiled without our
warning flags (`SYSTEM`), an API the team can read, and maintenance. Speed matters little: a scene
file is a few kilobytes, read once per render.

Options considered:

- **nlohmann/json:** MIT, header-only, the most used JSON library in C++, with releases and a
  CMake target. The code reads like the file: `json.at("camera").at("screenWidth").get<double>()`.
  `at` throws an exception that names the missing field, and a parse error gives the line and
  column. Slow to compile (one large header) and not the fastest at run time.
- **RapidJSON:** MIT, header-only, much faster. But its API is harder to read (`Value`,
  allocators, `GetDouble()` after `IsDouble()` checks by hand), and its last release is from 2016.
- **simdjson:** Apache-2.0, the fastest reader. Built for gigabytes of JSON; its on-demand API has
  rules (read fields in order, values valid only while the buffer lives) that we do not need.
- **Boost.JSON:** good API, but it brings Boost, to install in the Dockerfile.
- **Another format with our own reader** (one object per line): no library, but the client sends
  JSON.

## Decision

- We read JSON with **nlohmann/json**, fetched by CMake `FetchContent` from
  https://github.com/nlohmann/json and pinned to the release `v3.12.0`. We fetch the release's
  archive (`json.tar.xz`, about 100 KB) and not the Git repository (a clone of about 190 MB); a
  SHA-256 hash (`URL_HASH`) checks that the archive is the one we chose. `FetchContent_Declare`
  marks it `SYSTEM`, so our warning flags do not apply to its code.
- Only `src/scenefile/` includes it, as only `src/output/` includes LodePNG and stb: the rest of
  the code receives a `Scene` and a `Camera`, never a JSON value.
- Errors from the library (`nlohmann::json::exception`) are turned into `std::runtime_error` by the
  scene file reader, so callers only know the standard exceptions.

## Status

Proposed

## Consequences

- Nothing to install; the first configure downloads the library, so it needs internet access, like
  Catch2, LodePNG and stb.
- A third fetched dependency in the main `CMakeLists.txt`, pinned to a release and its hash:
  upgrades are manual, and change both the URL and the hash.
- The file that includes it compiles slowly (a few seconds); keeping it in one `.cpp` limits this.
- MIT: its licence notice must stay in its files, which we do not copy into our repository.
- If scene files grow to hundreds of megabytes (models inside the JSON), reading speed will matter
  and this choice must be looked at again.
