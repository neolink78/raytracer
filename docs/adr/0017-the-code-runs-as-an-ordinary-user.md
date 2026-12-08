# 17. The code runs as an ordinary user, set in the Dockerfile

## Context

The client's requirement 10 (`rfc/00-overview.md` in the RFC repository) says how every controller
and every worker is run: "the client builds the container's image from `.devcontainer/`, then runs
`make build` in it. Features, Docker Compose and commands such as `postCreateCommand` are not run:
everything the build needs is in the Dockerfile. The code runs as an ordinary user, not root."

The client runs the container with Docker itself, not with an editor. So only what the Dockerfile
says applies: the settings of `devcontainer.json` are not read.

Our base image, `mcr.microsoft.com/devcontainers/cpp:1-ubuntu-24.04`, already has an ordinary user,
`vscode`. But a Docker image runs as root unless its Dockerfile says otherwise, and ours did not.
Pull request #3 added `USER vscode` at the end of the Dockerfile, without an ADR. Issue #4 asked
for this ADR, to decide it together.

Alternatives considered:

- **Stay root:** refused by requirement 10.
- **`remoteUser` or `containerUser` in `devcontainer.json`:** only editors and the dev container
  tools read them; the client's `docker run` does not, so the code would still run as root.
- **Create our own user in the Dockerfile** (`useradd`): works, but adds lines for what the base
  image already gives.
- **Ask the client to run the container with `--user`:** the client's command is fixed by the RFC,
  not by us.

## Decision

- The last line of `.devcontainer/Dockerfile` is `USER vscode`: the user of the base image, not
  root. Whoever starts the container, the client, the CI (ADR 0005) or a contributor's editor
  (ADR 0001), the code runs as `vscode`.
- Everything that needs root (installing packages with `apt-get`) comes before that line.
- Everything the build needs is in the Dockerfile: `postCreateCommand` in `devcontainer.json` is
  only a convenience for contributors, and `make build` works without it.

## Status

Proposed

## Consequences

- Our programs cannot install packages, or write outside the folders `vscode` may write to. A later
  `RUN` that needs root must go before `USER vscode`.
- The CI runs as `vscode` too: a test that only passes as root fails in the CI first.
- The files the programs write (`image.jpg`, the build folder, and later `runs/` from requirement 7)
  belong to `vscode` (uid 1000 in the base image). In a folder shared with the host, a user with
  another uid may not be able to write or delete them; the editors handle this for contributors,
  the client's `docker run` may not.
- Questions for the client, through the RFC: how is the project's folder given to the container
  (copied, or mounted, and owned by which uid)? Can `vscode` write `runs/` at the root of the
  project?
- This ADR records a decision already merged (#3). If the group refuses it, `USER vscode` must be
  removed, and requirement 10 is no longer met.
