# 26. A worker that connects to a controller, as part 03 of the RFC says

## Context

The client runs every worker with `make worker CONTROLLER=host:port GROUP=name LOGIN=login`
(requirement 10 of `rfc/00-overview.md` in the RFC repository). Our project has no such command,
and no network code: the program renders a scene file and writes `image.jpg` (ADR 0022).

Part 03 of the RFC ("Connection") is merged. It says what a worker does before any work:

- connect over TCP to the controller's address, and to nothing else;
- every message, both ways, is a 4-byte unsigned length, big-endian, then that many bytes of UTF-8
  JSON: one object with a string field `type`. A length of 0 or over 64 MiB (67 108 864 bytes), or
  bytes that are not such an object, or an unknown `type`, close the connection;
- send `hello` first, without waiting: `{"type": "hello", "version": 1, "group": ..., "login": ...}`;
- wait for `welcome` (with an `id`) for as long as the connection is open: the client's gateway
  holds a worker until a controller starts;
- after `error` (with a `reason`), a close or a failed connection: print the reason, wait at least
  1 second, connect again, and never stop.

Part 04 ("Tasks and results": the scene, tasks, pixels) is still a pull request (RFC #10). Groups
want to try their workers with other groups' controllers today, behind the client's gateway
(`client/gateway/` in the RFC repository), which can crash, freeze or cut a connection.

Alternatives considered:

- **Asio** (standalone, Boost licence, header-only): works on Linux, macOS and Windows. But it is a
  new fetched library, and its API (an `io_context`, handlers, `error_code`s) is more than we need
  to read and write bytes on one connection.
- **POSIX sockets** (`socket`, `connect`, `send`, `recv`, `getaddrinfo`): nothing to fetch, a few
  calls the team can read in the manual. They do not exist on Windows (Winsock differs).
- **Wait for part 04 and write the whole worker at once:** one ADR, but nothing to try today, and
  part 03 is the part every controller needs first.
- **A `worker` mode in the `raytracer` program** (`raytracer --worker ...`): one program, but its
  `main` would mix two jobs and two sets of arguments.

## Decision

- **A second program, `worker`,** built from `src/worker_main.cpp` (next to `main.cpp`, ADR 0009).
  It takes three arguments: `worker <host:port> <group> <login>`. A missing or empty argument, or
  an address that is not `host:port` with a port from 1 to 65535, prints how to use it and fails:
  that is a mistake in the command, not in the network.
- **`make worker`** builds, then runs `./build/$(PRESET)/worker $(CONTROLLER) $(GROUP) $(LOGIN)`, in
  the manner of `make run` (ADR 0004, ADR 0022).
- **POSIX sockets**, in a class `Connection` (`src/net/connection.{h,cpp}`): it connects to a host
  and a port (the host may be a name, such as `host.docker.internal`, found with `getaddrinfo`),
  sends all the bytes it is given, receives exactly the number of bytes asked for, and closes its
  socket in its destructor. It cannot be copied. A failure or a close throws `std::runtime_error`.
  It sends with `MSG_NOSIGNAL`: writing to a closed connection must not kill the worker.
- **Framing**, in `src/protocol/frame.{h,cpp}`: turning a JSON text into a length and bytes, and
  reading a length from 4 bytes. A length of 0 or over 67 108 864 throws. These functions know
  nothing of sockets: they are tested without a network.
- **Messages**, in `src/protocol/message.{h,cpp}`: `helloMessage(group, login)` writes the `hello`
  text, and `parseMessage(text)` reads a received text into a `Message` (`type`, `id`, `reason`).
  It throws on bytes that are not a JSON object with a string `type`, on a type other than
  `welcome` and `error`, on a `welcome` without a non-empty string `id`, and on an `error` without
  a non-empty string `reason`. Fields it does not know are ignored (part 03, rule 8).
- **The loop**, in `src/worker/worker.{h,cpp}`, never ends:
  1. connect; send `hello`;
  2. read messages: on `welcome`, print the id and keep reading; on `error`, print the reason and
     close;
  3. any exception (connection refused, closed, wrong length, wrong message) is printed and closes
     the connection;
  4. wait 1 second, go back to 1.

  There is no time limit while waiting for `welcome` (part 03, rule 6), and nothing is kept from
  one connection to the next.
- The worker prints each step on its own line, flushed at once: `connecting to ...`,
  `welcome, id 7`, `error from the controller: ...`, `connection lost: ...`.
- **nlohmann/json is also used by `src/protocol/`.** This replaces one point of ADR 0021: "Only
  `src/scenefile/` includes it". The rest of ADR 0021 stands: outside these two folders, the code
  never receives a JSON value.
- **On Windows**, the `net/`, `protocol/` and `worker/` code, the `worker` program and their tests
  are not built (`if(NOT WIN32)` in CMake). The client runs the worker in the Linux dev container.
- **Part 04 is a later ADR**, once RFC #10 is merged. It will add the messages that follow
  `welcome` (`scene`, `ready`, `task`, `result`, ...) to `parseMessage` and to the loop.

## Status

Accepted

## Consequences

- The worker can be tried today against any controller that follows part 03, behind the client's
  gateway: it says `hello`, waits, receives `welcome`, and comes back after `crash`, `freeze` and
  `cut` (see the gateway's README).
- Until part 04 is done, a controller that sends a `scene` after `welcome` gets its connection
  closed (an unknown type, part 03 rule 8), and the worker connects again every second. This is
  what part 03 asks, not a bug, but the worker renders nothing yet.
- The tests of `Connection` open a listening socket on `127.0.0.1` in the test itself: they need no
  outside network, so they run in the CI's container.
- The worker runs from the `unix-debug` preset by default, as `make run` does. Rendering in a debug
  build is slow: part 04 may need `PRESET=unix-release`, or a change to the default.
- `host.docker.internal` resolves inside a container with Docker Desktop. With Docker Engine on
  Linux, the container needs `--add-host=host.docker.internal:host-gateway`.
- Windows without the container can no longer build everything the project has: only the renderer
  and its tests. Moving to Asio later would change `Connection` only.
- A worker with a wrong `host` (a typo) never stops: it prints the error and tries again every
  second, as part 03 asks.
