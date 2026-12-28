# ASGC Game Jam 2026

Welcome to the official repo for the ASGC Game Jam 2026!

This project exists to give people a chance to build something real together. Programmers, artists, designers, writers, composers, and QA testers collaborate on the project, learn from one another, and build work they can include in their portfolios.

## Getting Started

- Read [Docs/SETUP.md](./Docs/SETUP.md) to get your development environment ready
- Read [CONTRIBUTING.md](./CONTRIBUTING.md) before making your first contribution
- Review [the project backlog](https://github.com/orgs/ASGC-Game-Jam/projects/1). Ask Tech for access if needed.

## Documentation

See the [documentation index](./Docs/README.md) for the complete list.

- [Tech Standards](./Docs/Standards/Tech%20Standards.md) — naming conventions, content structure, and Blueprint rules
- [Game Development Patterns & Principles](./Docs/Archive/Game%20Development%20Patterns%20%26%20Principles.md) — archived general patterns reference
- [Choosing a Gameplay Class](./Docs/Architecture/Choosing%20a%20Gameplay%20Class.md) — GameMode vs GameState vs PlayerController vs PlayerState vs Pawn, and where a given piece of state belongs
- [Spawning the Player](./Docs/Gameplay%20Features/Spawning%20the%20Player.md) — how the player character actually gets into the level, and why it sometimes doesn't
- [Game Framework Classes](./Docs/Architecture/Game%20Framework%20Classes.md) — how GameMode, PlayerController, PlayerState, and Character are split between C++ and Blueprint
- [Replicated State Pattern](./Docs/Architecture/Replicated%20State%20Pattern.md) — how server-authoritative state broadcasts changes to the rest of the game
- [Git plugin and asset locking workflow](./CONTRIBUTING.md#locking-assets-before-you-edit-them) — Unreal checkout, PR locks, and CLI fallback
- [Git Hygiene](./Docs/Standards/Git%20Hygiene.md) — branching and commit practice
- [Discoveries](./Docs/Gameplay%20Features/Discoveries.md) — authored knowledge, acquisition, inspection and progression requirements
- [Releases](./Docs/RELEASES.md) — build and versioning process

## Technology

- Unreal Engine 5.8.4
- C++ & Blueprints
- GitHub
- [Git LFS](https://git-lfs.com/) ([project Gitea server](https://asgc.freemyip.com/))

## Style and Coding Standards

- [Epic’s Unreal Engine coding standard](https://dev.epicgames.com/documentation/unreal-engine/epic-cplusplus-coding-standard-for-unreal-engine)
- [Project Technical Standards](./Docs/Standards/Tech%20Standards.md)

## License

The project is licensed under the GNU Affero General Public License v3.0 (AGPL-3.0).

The intent is simple, this project should remain open.
Contributors should always be able to point to their work, learn from each other, and build on what came before without the project disappearing behind closed doors.

See the [LICENSE](./LICENSE) file for the full license.

## Questions

If you're unsure about anything, join the ASGC discord!
