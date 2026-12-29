# Interaction

## Overview

Interaction is split between two components:

- **`AC_Interactor`** sits on the player (`BP_AtlantisPlayerCharacter`). Every frame it looks along the camera view and finds the interactable the player is aiming at. When the player presses interact, it uses that interactable.
- **`AC_Interactable`** sits on anything the player can use: pipes, doors, NPCs, hiding spots, pickups. It highlights while the player looks at it, shows a [key prompt](#key-prompt) and fires **On Interacted** when it is used.

Both are Blueprint children of C++ components (`UAtlantisInteractorComponent` and `UAtlantisInteractableComponent`, in `Source/ProjectAtlantis/.../Interaction/`). The Blueprints hold the configuration; the C++ holds the logic. Both live in `Content/ProjectAtlantis/Core/Interactables/`.


## Input

**The interact input is already wired. Do not add an `IA_Interact` input node to your Blueprints.**

- `IA_Interact` (`Core/Engine/Input/Actions/`) is mapped in `IMC_Interaction` (`Core/Engine/Input/`), which `BP_AtlantisPlayerCharacter` adds.
- `AC_Interactor` binds `IA_Interact` itself, in C++, through its **Interact Action** property.
- Pressing interact uses whatever the player is currently looking at. Your Blueprint only reacts to **On Interacted**.

Adding your own `IA_Interact` node would run your logic on every press, whether or not the player is looking at your object, and on top of the interactor.


## How it works

### Focus

Every tick, `AC_Interactor`:

1. Gets the camera's location and direction.
2. Sweeps a sphere (**Trace Radius**) along the view on the **Interact** trace channel. The sweep starts level with the player rather than at the camera, so objects between the camera and the player are skipped, and it is as long as **Look Range** or **Interaction Range**, whichever is bigger.
3. Takes the **first thing that blocks the Interact channel**. If that actor has an `AC_Interactable` that is enabled, the player is **looking at** it (**Get Looked At Interactable**). Anything else (a wall, a rock) blocks the view.
4. If that interactable is also within **Interaction Range**, it becomes the **focus** (**Get Focused Interactable**). Only the focus highlights and can be used. The part between the two ranges is just for the prompt.

When the focus changes, the old interactable fires **On Unfocused** and the new one fires **On Focused**, and the highlight moves. The interactor also fires its own **On Focus Changed**.

Highlight and the focus events only happen for a pawn driven by a local player.

### Using

Pressing interact refreshes the focus and calls **Try Interact** on the focused interactable. If it is enabled, it fires **On Interacted** with the interactor's owner (the player) as **Interactor**. If **Single Use** is on, it disables itself first.

You can also trigger it from code or Blueprint: **Interact** on the interactor, or **Try Interact** on the interactable.


## Making an object interactable

1. Add the **`AC_Interactable`** component to your actor.
2. Make sure the mesh (or a collision shape) the player aims at **blocks the `Interact` trace channel**. `BlockAll` does; for `Custom`, set **Interact** to **Block**. See [Collision](#collision).
3. Select `AC_Interactable`, and in the Details panel's **Events** section click **+** next to **On Interacted**. Put your object's behavior after that event.
4. Play and look at the object: it should show the key prompt and highlight. If it doesn't, see [Troubleshooting](#troubleshooting).

Want a different hit area than the mesh (for example a bigger, easier target)? Set the mesh to ignore **Interact**, and add a shape that blocks **Interact** and ignores everything else. Keep that shape from poking through walls, or it can be used from the other side.

Example: `Content/Developers/ramiro/BP_InteractablePipe`.


## Interactable options (`AC_Interactable`)

| Property / function | What it does |
|---|---|
| **Enabled** | Off = can't be focused or used. Change it at runtime with **Set Interaction Enabled**; disabling clears the focus and the highlight. |
| **Single Use** | Disables itself after the first successful interaction. |
| **Prompt Text** | Text next to the key in the prompt, like "Talk" or "Open". Empty = only the key. Read when the prompt appears, so a change shows the next time it appears. |
| **Prompt Class** | The prompt created on the actor at Begin Play. The Blueprint default is `AC_InteractPrompt`. Empty = no prompt. |
| **Marker Distance** | How close the player must be for the prompt to appear, in cm. The Blueprint default is 800. 0 = the prompt never shows. |
| **Show Nearby Marker** | Shows the small marker when the player is near but not looking at the object. Turn it off for secrets and hidden clues: the prompt then only appears when the player looks at them. |
| **Prompt Offset** | Moves the prompt away from the center of the actor's meshes, in the actor's local space. |
| **Highlight When Focused** | Puts **Highlight Material** as an overlay on all of the actor's meshes while it is focused. |
| **Highlight Material** | The overlay. The Blueprint default is `MaterialLibrary/Interactable/MI_Interactable_Outline`. A warning is logged if highlight is on but this is empty. |
| **On Interacted** (Interactor) | The object was used. Put the object-specific behavior here. |
| **On Puzzle Step Completed** (Interactor) | A use counted in an [Atlantis Puzzle Group](#puzzle-groups-atlantis-puzzle-group). Put the solved look here, like a mesh swap: unlike **On Interacted**, it doesn't fire for a wrong or out of turn use. |
| **Set Prompt Can Open** / **Can Prompt Open** | While off, the prompt stays the small marker even when the player looks at the object. In Order puzzle groups use it for members whose turn has not come. |
| **On Focused** / **On Unfocused** (Interactor) | The player started or stopped looking at it. |
| **Is Focused**, **Can Interact** | Queries for your own logic. |


## Interactor settings (`AC_Interactor`)

Set on the Blueprint; the C++ has no defaults.

| Property | Current value | What it does |
|---|---|---|
| **Interaction Range** | 300 | How close an object must be to be focused and used, measured from the player, not the camera. 0 = nothing can be focused (a warning is logged). |
| **Look Range** | 800 | How far away the player can look at an object, so its prompt can start to open before it is in reach. Never less than **Interaction Range**. |
| **Trace Radius** | 15 | Radius of the sweep. Bigger is more forgiving on small objects. 0 = a line trace. |
| **Trace Channel** | Interact | Must be the project's **Interact** trace channel. |
| **Interact Action** | `IA_Interact` | The input that triggers an interaction. Empty = the button does nothing (a warning is logged). |
| **Draw Debug** | off | Draws the sweep: green up to what it hit, with a green sphere at the hit point (drawn on top, so the character doesn't hide it); red when it hit nothing. |


## Key prompt

Every actor with `AC_Interactable` gets its own prompt when the level starts. There is nothing to add or wire. The options are on `AC_Interactable` (see [above](#interactable-options-ac_interactable)).

| The player is | The prompt shows |
|---|---|
| Within **Marker Distance**, not looking at the object | A small marker, if **Show Nearby Marker** is on and nothing blocks the view |
| Looking at it, but it is not its turn in an **In Order** puzzle group | The small marker |
| Looking at it, out of reach | Opens a little more the closer the player gets |
| Looking at it, within **Interaction Range** | Fully open: the object can be used |

The prompt is hidden while the object is disabled (including a used **Single Use** object), while the game is paused, and while the player is inspecting an object.

Three pieces work together:

- **`AC_InteractPrompt`** (`Core/Interactables/`, C++ parent `UInteractPromptComponent`) decides when the prompt shows and how open it is. Its settings apply to every prompt:
  - **Open Time** (0.2): seconds to open or close completely.
  - **Max Open Out Of Reach** (0.9): how far it can open while the object is out of reach.
  - **Sight Channel** (Visibility): what hides the small marker, like a wall between the camera and the object.
- **`WBP_InteractPrompt`** (`UI/`, C++ parent `UInteractPromptWidget`) decides how it looks. It reacts to **On Open Changed** (0 = small marker, 1 = fully open) and **On Prompt Text Changed**.
- **`M_UI_InteractPrompt`** (`UI/`) draws the shape.

The key is always shown as "F" for now. It does not change with the input device or the key binding.


## Puzzle groups (`Atlantis Puzzle Group`)

A puzzle group is a set of interactables that must all be used to solve a puzzle (for example, three pipes that open a door).

1. Place an **Atlantis Puzzle Group** actor in the level (Place Actors → search "Atlantis Puzzle Group").
2. Add the puzzle's actors to **Members**. Any actor with `AC_Interactable` works: no special parent class, and nothing to wire in the member. The group listens to them itself. The `AC_Interactable` must already be on the actor when the level starts (not added at runtime).
3. Pick an **Order**: **Any Order**, or **In Order** (the order of the Members list; using one out of turn doesn't count).
4. In the Level Blueprint (or wherever), bind **On Group Completed** to what should happen, like opening a door.

The members still run their own **On Interacted** logic (sounds, animations); the group just counts them.

Only the player's uses count. Uses by AI don't. When a use doesn't count (out of turn, by AI, or after the puzzle is solved), a **Single Use** member gets its use back, so it can't lock the puzzle.

A member that counted is disabled, so its prompt disappears and it can't be used again until **Reset Puzzle**. With **In Order**, only the next member's prompt opens; the others stay small markers. To change how a member looks once it counted, use **On Puzzle Step Completed** on its `AC_Interactable`.

| Name | What it does |
|---|---|
| **On Step Completed** (Group, Member, Completed Count) | Fired each time a member counts. Use it for progress feedback. |
| **On Group Completed** (Group) | Fired when every member has been used. Fires again if the puzzle is reset and solved again. |
| **Is Complete** / **Get Completed Count** | Current progress. |
| **Reset Puzzle** | Clears progress and re-enables the members that were used. It does not undo what the members did in **On Puzzle Step Completed**. |

Problems (empty Members, an empty slot, a member listed twice, a member without `AC_Interactable`) are logged as warnings on Begin Play. Bad entries are skipped, and the group completes once every usable member has been used.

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
4. **It's out of range.** The range is measured from the player, not the camera. A prompt that is not fully open means the object is still out of reach.
5. **It's focused but doesn't highlight.** **Highlight When Focused** is off or **Highlight Material** is empty (check the log).

**The key prompt doesn't show:**

1. **Prompt Class** is empty or **Marker Distance** is 0 on that object.
2. The object is disabled, or was **Single Use** and already used.
3. It only shows when you look straight at the object: **Show Nearby Marker** is off, or something blocks the **Sight Channel** between the camera and the center of the object.
4. It's in the wrong place, like inside another object or in the floor: move it with **Prompt Offset**.

**Interact runs my logic even when I'm not looking at the object:** you added an `IA_Interact` input node. Remove it and use **On Interacted**.
