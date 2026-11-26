# IRL - Hello World

Proof of concept for a multiplayer survival sandbox.

Start with nothing. Gather, craft, build shelter, trade, survive — and watch the
world grow around you. The PoC is deliberately small in scope but architected so
every system scales into the full vision: from bum with nothing to a
multi-star-system civilization.

**"Promise the world — build while they play."**

## Stack

- Unreal Engine 5 (5.6 target)
- C++ core, Blueprint subclasses for tuning
- Dedicated-server multiplayer (self-hostable)
- Git LFS for binary assets

## Status

Pre-scaffold. See `docs/ARCHITECTURE.md` for the design.

## Repo layout (planned)

- `Source/` — C++ game code + dedicated server target
- `Content/` — UE assets
- `docs/` — architecture and design decisions
- `Tools/` — build/packaging scripts
