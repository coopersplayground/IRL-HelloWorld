# Architecture — IRL: Hello World

## Vision (the 10-year version)

A game of real life: start as a bum with nothing on modern-day Earth.
Survive → befriend → build a clan → community → town → city (with a
player-chosen government) → armies/defense → spacefaring → Moon → Mars →
warp drive → multi-star-system civilization. Persistent multiplayer world,
player + AI economy (barter, trade, loans), AI characters that can be
befriended and join your group. Admins act as a hidden "Federation"
setting world/space laws that players discover as they progress.

**"Promise the world — build while they play."** The world streams and
grows around players as they advance; new regions/systems are added
without stopping the game.

## Reality check

This is ~4 games stacked (survival sandbox + colony sim + MMO economy +
4X). It is only achievable as a milestone ladder where every rung is a
complete playable game on its own.

| Stage | Scope | Comparable |
|-------|-------|------------|
| M0 — Hello World (PoC) | One island, gather→craft→build→survive a night, 5-10 player dedicated server, one NPC trader | The Forest |
| M1 — Settle | Persistence, clans, building tiers, barter + currency, NPC befriending | Rust/Palworld |
| M2 — Civilize | Towns/cities, government structures, armies, raids | Ark tribes + light 4X |
| M3 — Space | Rockets/launch, Moon & Mars as separate server worlds, resource logistics | Deliver Us Mars + civ |
| M4 — Warp | Multi-system expansion, Federation meta-layer | Stellaris-lite |

## Locked decisions (PoC)

- **Engine:** Unreal Engine 5, C++ base classes + Blueprint subclasses.
- **Look:** blocky/Minecraft-style aesthetic, LOW code overhead. Fixed
  terrain (UE Landscape); NO real voxel engine — players place/remove
  grid-snapped blocky structures (ARK-style snap building).
- **Multiplayer:** dedicated-server model from day one. Everything is
  built replication-aware. Target 10-50 players per world.
- **Economy:** server-authoritative always. Client requests; server
  decides. (Anti-dupe by construction.)
- **World growth:** "build while they play" → chunked region streaming +
  server-driven unlocks; later planets = separate server worlds with
  travel transitions (a launch IS a loading screen).
- **Replication:** evaluate UE Iris (5.5+) vs legacy replication early.

## PoC core loop (M0)

1. Spawn on island **empty-handed** — punch trees bare (Rust-style;
   `ToolTier=0` harvesting built in, tools amplify later)
2. Harvest resource nodes (tree → wood, rock → stone)
3. Craft simple pieces: campfire, foundation, wall, door
4. Snap-place them on the build grid
5. Survive a night wave of one creature type
6. Walk up to NPC trader, trade resources for a tool

## Class skeleton (built to scale)

- `ASurvivalCharacter` — movement/interaction; later gains EVA/0g modes
- `UInventoryComponent` — replicated container, data-driven items
- `AResourceNode` — harvestable with health/respawn
- `ABuildablePiece` — grid snap, replicated placement, ownership
- `UCraftingComponent` / data-table recipes
- `ATraderNPC` — interaction + deterministic trade logic
- `ACreatureBase` — simple AI (night wave)
- `AGameMode/AGameState` — server rules; `APlayerState` — clan identity later
- Persistence: server-side world snapshot (defer tech choice to M1)

## LLM/AI NPC roadmap (not in M0)

Strix Halo box (128GB unified) runs a local inference server
(llama.cpp/vLLM). NPCs get LLM personality/dialogue via HTTP — but ALL
trade decisions/prices are deterministic server code. The LLM makes them
charming, never richer or poorer.

## Tooling

- Dev box: Ryzen 9 9950X3D / RTX 5070 16GB / 64GB (UE5 work)
- Inference box: Linux, Strix Halo, 128GB unified
- Second agent (Cosmo/Muse): code review passes + owns NPC-inference
  integration

## Open questions (defer until M0 is fun)

- World size & region unlock cadence
- Wipe/persistence policy
- Government mechanics (how much simulation vs permission flags)
- PvP rules (full-loot vs safe zones)
