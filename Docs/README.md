# Project Atlantis Documentation

Start with [development setup](./SETUP.md), then read [contributor guidelines](../CONTRIBUTING.md) and the [technical standards](./Standards/Tech%20Standards.md).

## Project and contributor guides

- [Development setup](./SETUP.md)
- [Release process](./RELEASES.md)
- [Git hygiene](./Standards/Git%20Hygiene.md)
- [AI and LLM stance](./Standards/Our%20AI-LLM%20Stance.md)

## Architecture

- [Choosing a Gameplay Class](./Architecture/Choosing%20a%20Gameplay%20Class.md)
- [Game Framework Classes](./Architecture/Game%20Framework%20Classes.md)
- [Replicated State Pattern](./Architecture/Replicated%20State%20Pattern.md)

These documents explain Unreal framework ownership and the project's C++ and Blueprint conventions. Read them together before introducing new framework-level state.

## Gameplay features

- [Discoveries](./Gameplay%20Features/Discoveries.md) — knowledge, acquisition, inspection and requirements
- [Interaction](./Gameplay%20Features/Interaction.md)
- [Checkpoints and caught response](./Gameplay%20Features/Checkpoints.md)
- [Examine Mode](./Gameplay%20Features/Examine%20Mode.md) — camera prototype and current inspection reference
- [Guard Detection](./Gameplay%20Features/Guard%20Detection.md)
- [Guard Patrol and Search](./Gameplay%20Features/Guard%20Patrol%20%26%20Search.md)
- [Hiding Spots](./Gameplay%20Features/HidingSpots.md)
- [Reacting to Player Movement](./Gameplay%20Features/Reacting%20to%20Player%20Movement.md)
- [Spawning the Player](./Gameplay%20Features/Spawning%20the%20Player.md)
- [Swimming AI Navigation](./Gameplay%20Features/Swimming%20AI%20Navigation.md)
- [Tutorial Tips](./Gameplay%20Features/Tutorial%20Tips.md)

The C++ implementation and current Blueprint configuration are the reference for feature behaviour. Prototype and compatibility notes are labeled; open issues describe work that is not yet implemented.

## Tools and testing

- [Automated Tests](./Tools%20and%20Testing/Automated%20Tests.md)
- [Debug Menu](./Tools%20and%20Testing/Debug%20Menu.md)
- [Screenshot Captures](./Tools%20and%20Testing/Screenshot%20Captures.md)
- [Gitea 2FA](./Tools%20and%20Testing/Gitea%202FA.md), only when applicable to your authentication setup

## Art and audio

The original VFX showcase notes describe the authored assets and prototyping decisions. Use the current asset in Unreal for final material and Niagara defaults.

- [Swimming Animations](./Art%20and%20Audio/Swimming%20Animations.md)
- [UI Audio](./Art%20and%20Audio/UI%20Audio.md)
- [Sound Styles Testing](./Art%20and%20Audio/Sound%20Styles%20Testing.md)
- [Underwater Visuals](./Art%20and%20Audio/Underwater%20Visuals.md)
- [Water Leak Effects](./Art%20and%20Audio/Water%20Leak%20Effects.md)
- [Additional Bubble VFX Variants](./Art%20and%20Audio/Additional%20Bubble%20VFX%20Variants.md)
- [Initial Smoke, Steam and Dirt Emitters](./Art%20and%20Audio/Initial%20Implementation%20of%20Smoke_Steam_Dirt%20Emitters.md)

## Analytics

- [Gameplay Analytics Manager](./Analytics/Gameplay%20Analytics%20Manager.md)

## Archive

Archived documents are retained for historical reference, not as current implementation instructions.

- [Legacy Perception Evaluator](./Gameplay%20Features/Perception.md), superseded by Guard Detection
- [Discovered Clues](./Archive/Discovered%20Clues.md), legacy Journal investigation model
- [Game Development Patterns and Principles](./Archive/Game%20Development%20Patterns%20%26%20Principles.md), general educational reference

## Documentation maintenance

Prefer project-specific architecture, contracts, procedures and rationale over reproducing general Unreal tutorials. Link to official engine documentation for generic concepts. Verify source classes, exported Blueprint references, project configuration, scripts and asset paths when updating a document. Use PIE and packaged builds to verify runtime behaviour. When moving a document, update relative links and references from other files. Use GitHub issues and pull requests for temporary work items and defects.
