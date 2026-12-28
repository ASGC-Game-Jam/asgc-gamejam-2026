# Game Framework Classes

C++ defines shared systems, contracts and authoritative state. Blueprints provide composition, assets and designer-facing configuration.

## Project classes

| Role | Native class | Blueprint |
|---|---|---|
| Character | `AAtlantisPlayerCharacter` | `BP_AtlantisPlayerCharacter` in Core/Characters |
| PlayerController | `AAtlantisPlayerController` | `BP_AtlantisPlayerController` in Core/PlayerControllers |
| PlayerState | `AAtlantisPlayerState` | `BP_AtlantisPlayerState` in Core/PlayerState |
| GameMode | `AGameModeBase` | `BP_AtlantisGameMode` in Core/GameModes |

Project settings define `BP_AtlantisGameMode` as the global default in [DefaultEngine.ini](../../Config/DefaultEngine.ini). Main menu and test maps can override the GameMode. Configure the pawn, controller and PlayerState classes in the GameMode defaults. Check the map override before diagnosing a spawn problem.

| C++ base | Blueprint child |
|---|---|
| Replicated properties, validation and delegates | Component composition and asset references |
| Interfaces and reusable behaviour | Designer tuning, presentation and level-specific behaviour |
| Shared control and state APIs | Input Mapping Context and action assignment |

Do not add hard Blueprint asset dependencies between framework roles. Use the engine's framework getters, interfaces, components and shared subsystem APIs. Reference: [Choosing a Gameplay Class](./Choosing%20a%20Gameplay%20Class.md).

When reparenting a Blueprint, remove or migrate duplicate functions, variables and dispatchers that collide with the new native parent. Recompile and check the Message Log before committing. Put gameplay-specific native classes in the appropriate feature folder; use Core for shared foundation classes.

## Player state and oxygen

Bind to state delegates instead of polling. See [Replicated State Pattern](./Replicated%20State%20Pattern.md).

- Ballast consumers read `GetBallastState()` and subscribe to `OnBallastChanged`.
- Oxygen consumers access the PlayerState's `GetOxygenComponent()` and bind to its change events.
- `IsVerticalSwimmingAllowed()` allows player-controlled vertical swimming in Wander.
- `IsLowerSurfaceWalkingAllowed()` permits lower-surface attachment in Descend. `IsUpperSurfaceWalkingAllowed()` permits upper-surface attachment in Ascend. The movement component owns surface detection and attachment; these functions only report ballast compatibility.
- Actual surface walking is available through the movement component's `IsSurfaceWalking()`. The PlayerState currently maps custom movement modes to None.

## Controls

`AAtlantisPlayerController` owns the player's Enhanced Input contexts.

- `CurrentMappingContexts`: contexts requested by gameplay.
- `bControlsEnabled`: true when the controller's gameplay contexts are enabled.
- `ControlPriorities`: the priority used to reapply each context.
- `InputRestrictions`: named requesters that temporarily restrict a context.

Use the shared controls API:

```cpp
Controller->AddControls(SwimmingContext);       // Default priority is 0
Controller->RemoveControls(SwimmingContext);    // Remove a context
Controller->DisableAllControls();                // Withdraw gameplay contexts
Controller->EnableAllControls();                 // Reapply stored contexts and priorities
Controller->ClearAllControls();                  // Withdraw and clear the requested contexts
```

For temporary restrictions, use `RestrictControls(RequesterId, MappingContext)` and `UnrestrictControls(RequesterId, MappingContext)` with matching IDs. The final requester to release a context restores it. Use this API instead of directly adding or removing contexts through the local-player subsystem.

Bind to `OnControlsChanged`, `OnControlsEnabled`, and `OnControlsDisabled`. The controller supports per-context priorities through the second argument of `AddControls`; higher priority contexts take precedence.

Movement context selection follows the pawn's physics volume. The controller initializes the contexts on possession and pawn replication; the movement component updates them on volume changes. `IMC_Swim` is selected underwater, `IMC_Default` otherwise. Blueprint defaults assign both. Ballast input uses `IA_BallastCycle` and `IA_BallastCycleBack`; the controller commits the pending selection after the configured delay.

The [debug menu](../Tools%20and%20Testing/Debug%20Menu.md) and [inspection](../Gameplay%20Features/Discoveries.md#inspection) use separate control contexts. Avoid binding competing input actions on unrelated Blueprints.

## Repositioning the player

```cpp
Character->MoveToStart();
Character->MoveToTransform(TargetTransform);
```

These functions apply transforms directly; they do not perform an authority check or a network RPC. Use the authority or standalone gameplay path. See [Spawning the Player](../Gameplay%20Features/Spawning%20the%20Player.md) and [Checkpoints](../Gameplay%20Features/Checkpoints.md).

Source: [AtlantisPlayerController.h](../../Source/ProjectAtlantis/Public/Core/AtlantisPlayerController.h), [AtlantisPlayerController.cpp](../../Source/ProjectAtlantis/Private/Core/AtlantisPlayerController.cpp), [AtlantisPlayerCharacter.h](../../Source/ProjectAtlantis/Public/Core/AtlantisPlayerCharacter.h), [AtlantisPlayerState.h](../../Source/ProjectAtlantis/Public/Core/AtlantisPlayerState.h).

Follow the [Tech Standards](../Standards/Tech%20Standards.md). For engine-level guidance, see [Blueprint vs. C++](https://dev.epicgames.com/documentation/en-us/unreal-engine/coding-in-unreal-engine-blueprint-vs-cplusplus) and [Enhanced Input](https://dev.epicgames.com/documentation/en-us/unreal-engine/enhanced-input-in-unreal-engine).
