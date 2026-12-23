# Game concept

FPas Game is a cozy, endless island sandbox game without quests or win conditions.
It blends ideas from The Settlers 3, SimCity, Civilization, and Godus in a cute miniature hex-diorama style.

## Core loop

1. The player shapes terrain and places simple huts on a hexagonal island (`Topology.Hexagonal`, `Shape.Flat`).
2. Each hut spawns an autonomous agent with one clear role.
3. Agents walk, gather, plant, carry resources, and return home without micromanagement.
4. Light stockpile limits pace expansion so the player waits briefly for wood, stone, or fish before building more.

## Planned autonomous roles

| Role | Autonomous behavior |
| --- | --- |
| Forester (`Foerster`) | Plants saplings on empty meadow tiles near the hut and keeps the grove lush. |
| Woodcutter (`Holzfaeller`) | Finds mature trees, chops them down, and carries logs to storage. |
| Fisher (`Fischer`) | Walks to the pond dock, casts a line, and delivers fish to storage. |
| Builder (`Bauarbeiter`) | Picks up stored logs and stone to construct placed blueprints. |

## Planned player commands

- Raise, lower, or paint terrain tiles (meadow, water, beach, hill).
- Place and remove huts, paths, and storage sheds.
- Pause, resume, or speed up simulation time.
- Inspect an agent's current task and home hut.

## Non-goals

- No complex production chains or multi-tier trade economy.
- No mandatory missions, timers, or combat pressure.

[Back to README](../README.md) · [Architecture](README.md)
