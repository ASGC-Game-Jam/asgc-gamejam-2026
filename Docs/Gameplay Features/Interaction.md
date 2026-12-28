# Interaction

## Overview

Interaction is split between two components:

- **`AC_Interactor`** sits on the player (`BP_AtlantisPlayerCharacter`). Every frame it looks along the camera view and finds the interactable the player is aiming at. When the player presses interact, it uses that interactable.
- **`AC_Interactable`** sits on anything the player can use: pipes, doors, NPCs, hiding spots, pickups. It highlights while the player looks at it and fires **On Interacted** when it is used.

Both are Blueprint children of C++ components (`UAtlantisInteractorComponent` and `UAtlantisInteractableComponent`, in `Source/ProjectAtlantis/.../Interaction/`). The Blueprints hold the configuration; the C++ holds the logic. Both live in `Content/ProjectAtlantis/Core/Interactables/`.


## Input

**The interact input is already wired. Do not add an `IA_Interact` input node to your Blueprints.**

- `IA_Interact` (`Core/Engine/Input/Actions/`) is mapped in `IMC_Interaction` (`Core/Engine/Input/`), which `BP_AtlantisPlayerCharacter` adds.
- `AC_Interactor` binds `IA_Interact` itself, in C++, through its **Interact Action** property.
- Pressing interact uses whatever the player is currently looking at. Your Blueprint only reacts to **On Interacted**.

Adding another `IA_Interact` handler runs its logic on every press, including when the object is not focused. Use the existing interaction event.


## How it works

### Focus

Every tick, `AC_Interactor`:

1. Gets the camera's location and direction.
2. Sweeps a sphere (**Trace Radius**) along the view on the **Interact** trace channel. The sweep starts level with the player rather than at the camera, so objects between the camera and the player are skipped, and it is **Interaction Range** long.
3. Takes the **first thing that blocks the Interact channel**. If that actor has an `AC_Interactable` that is enabled, it becomes the focus. Anything else (a wall, a rock) blocks the view and nothing is focused.

When the focus changes, the old interactable fires **On Unfocused** and the new one fires **On Focused**, and the highlight moves. The interactor also fires its own **On Focus Changed**, for things like a prompt widget.

Highlight and the focus events only happen for a pawn driven by a local player.

### Using

Pressing interact refreshes the focus and calls **Try Interact** on the focused interactable. If it is enabled, it fires **On Interacted** with the interactor's owner (the player) as **Interactor**. If **Single Use** is on, it disables itself first.

You can also trigger it from code or Blueprint: **Interact** on the interactor, or **Try Interact** on the interactable.


## Making an object interactable

1. Add the **`AC_Interactable`** component to your actor.
2. Make sure the mesh (or a collision shape) the player aims at **blocks the `Interact` trace channel**. `BlockAll` does; for `Custom`, set **Interact** to **Block**. See [Collision](#collision).
3. Select `AC_Interactable`, and in the Details panel's **Events** section click **+** next to **On Interacted**. Put your object's behavior after that event.
4. Play and look at the object: it should highlight. If it doesn't, see [Troubleshooting](#troubleshooting).

Want a different hit area than the mesh (for example a bigger, easier target)? Set the mesh to ignore **Interact**, and add a shape that blocks **Interact** and ignores everything else. Keep that shape from poking through walls, or it can be used from the other side.

Example: `Content/Developers/ramiro/BP_InteractablePipe`.


## Interactable options (`AC_Interactable`)

| Property / function | What it does |
|---|---|
| **Enabled** | Off = can't be focused or used. Change it at runtime with **Set Interaction Enabled**; disabling clears the focus and the highlight. |
| **Single Use** | Disables itself after the first successful interaction. |
| **Prompt Text** | Text a prompt widget can show for this object, like "Talk" or "Open". |
| **Highlight When Focused** | Puts **Highlight Material** as an overlay on all of the actor's meshes while it is focused. |
| **Highlight Material** | The overlay. The Blueprint default is `MaterialLibrary/Interactable/MI_Interactable_Outline`. A warning is logged if highlight is on but this is empty. |
| **On Interacted** (Interactor) | The object was used. Put the object-specific behavior here. |
| **On Focused** / **On Unfocused** (Interactor) | The player started or stopped looking at it. |
| **Is Focused**, **Can Interact** | Queries for your own logic. |


## Interactor settings (`AC_Interactor`)

Set on the Blueprint; the C++ has no defaults.

| Property | Current value | What it does |
|---|---|---|
| **Interaction Range** | 300 | How far the sweep reaches, measured from the player, not the camera. 0 = nothing can be focused (a warning is logged). |
| **Trace Radius** | 15 | Radius of the sweep. Bigger is more forgiving on small objects. 0 = a line trace. |
| **Trace Channel** | Interact | Must be the project's **Interact** trace channel. |
| **Interact Action** | `IA_Interact` | The input that triggers an interaction. Empty = the button does nothing (a warning is logged). |
| **Draw Debug** | off | Draws the sweep: green up to what it hit, with a green sphere at the hit point (drawn on top, so the character doesn't hide it); red when it hit nothing. |


## Puzzle groups (`Atlantis Puzzle Group`)

A puzzle group is a set of interactables that must all be used to solve a physical puzzle (for example, three pipes that open a door).

**Current limitation:** this actor tracks member interactions, not player knowledge. Use [Discovery requirements](./Discoveries.md#gameplay-requirements) for knowledge-based progression. The puzzle actor still exists and its integration with Discovery progression is tracked in [#190](https://github.com/ASGC-Game-Jam/asgc-gamejam-2026/issues/190). Do not add a parallel Quest or Clue tracker.

1. Place an **Atlantis Puzzle Group** actor in the level (Place Actors → search "Atlantis Puzzle Group").
2. Add the puzzle's actors to **Members**. Any actor with `AC_Interactable` works: no special parent class, and nothing to wire in the member. The group listens to them itself. The `AC_Interactable` must already be on the actor when the level starts (not added at runtime).
3. Pick an **Order**: **Any Order**, or **In Order** (the order of the Members list; using one out of turn doesn't count).
4. In the Level Blueprint (or wherever), bind **On Group Completed** to what should happen, like opening a door.

The members still run their own **On Interacted** logic (sounds, animations); the group just counts them.

Only the player's uses count. Uses by AI don't. When an uncompleted member's use does not count (out of order, by AI or after the group is complete), it is re-enabled if **Single Use** is enabled. Members that already counted remain spent.

| Name | What it does |
|---|---|
| **On Step Completed** (Group, Member, Completed Count) | Fired each time a member counts. Use it for progress feedback. |
| **On Group Completed** (Group) | Fired when every member has been used. Fires again if the puzzle is reset and solved again. |
| **Is Complete** / **Get Completed Count** | Current progress. |
| **Reset Puzzle** | Clears progress and re-enables **Single Use** members. |

Problems (empty Members, an empty slot, a member listed twice, a member without `AC_Interactable`) are logged as warnings on Begin Play. Bad entries are skipped. The group completes once every usable member has been used; a group with no usable members never completes.

In C++, `UAtlantisInteractableComponent::OnInteractedNative` is the same event as **On Interacted** but also passes which interactable fired; that's what the group listens to.


## Collision

The project has two custom channels (Project Settings → Collision):

- **Interact** (trace channel): what the interactor sweeps on. **Default response: Block.** So everything blocks it unless its preset says otherwise, which is what lets walls hide objects behind them.
- **Interactable** (object channel): not used by this system.

Presets that **block** Interact: `BlockAll`, `BlockAllDynamic`, `CharacterMesh`, `Pawn`, `PhysicsActor`, `InvisibleWall` / `InvisibleWallDynamic` (Blocking Volumes), `WaterBodyCollision`, and any preset not listed below.

Presets that **ignore** Interact: `OverlapAll`, `OverlapAllDynamic` (most volumes, including physics/water volumes), `OverlapOnlyPawn`, `IgnoreOnlyPawn`, `Trigger`, `UI`, `NoCollision`, `Spectator`.

The player's own collision never blocks their sweep.

The sweep also passes through, even when they block Interact:

- **Volumes** (water, physics, blocking volumes, and so on).
- **Triggers**: shapes with Collision Enabled set to **Query Only** on an actor that has no `AC_Interactable`, like a door's open-trigger box. Solid geometry (**Query and Physics**) still blocks, so walls keep hiding what's behind them.


## Troubleshooting

**The object doesn't highlight / can't be used:**

1. **The mesh doesn't block Interact.** Check its collision preset against the list above.
2. **Something else blocks Interact first.** An invisible blocker in front of or around the object stops the sweep before it reaches it: a water body, or a shape with physics collision (Query and Physics) set to block. Volumes and query-only triggers are skipped (see above). Turn on **Draw Debug** on `AC_Interactor` and see where the green line stops.
3. **It's disabled.** **Enabled** is off, something called **Set Interaction Enabled** (false), or it was **Single Use** and already used.
4. **It's out of range.** The range is measured from the player, not the camera.
5. **It's focused but doesn't highlight.** **Highlight When Focused** is off or **Highlight Material** is empty (check the log).

**Interact runs my logic even when I'm not looking at the object:** you added an `IA_Interact` input node. Remove it and use **On Interacted**.
