# Checkpoints and the Caught Response

Checkpoints track the player's respawn location in the current world. They do not store player knowledge or represent a saved game.

## Place a checkpoint

1. Add an **Atlantis Checkpoint** (`AAtlantisCheckpoint`) actor to the level.
2. Size its Trigger box to the activation area.
3. Set its Spawn Point location and rotation. Clear enough space for the player capsule.
4. Set Order. Only a checkpoint with a higher order than the active one can replace it.
5. Enable Start Active on the first checkpoint.

`UAtlantisCheckpointSubsystem` is a WorldSubsystem. It exposes `TryActivate`, `GetActiveCheckpoint`, `GetRespawnTransform`, and `OnCheckpointActivated`.

## Caught response

`UAtlantisCaughtComponent` is configured on the player controller. With Caught Response Enabled, an enemy entering Combat with that player's pawn as its suspect starts a faded respawn sequence. It prevents overlapping caught sequences.

The response closes inspection, uncrouches the player, stops movement, and teleports the existing pawn to the active checkpoint. Without one, it falls back to the player's recorded start transform. It can refill oxygen and return enemies to their home positions, based on the component's settings. Enemy detection of the player is reset. It then restores controls as appropriate and broadcasts On Respawned.

Disable Caught Response Enabled only when the level is intended to use the guard's Combat behaviour instead. This is a soft fail, not a level restart. It does not reset the Discovery subsystem or reload an earlier save.

## Test

- Activate a checkpoint, then walk through a lower-order checkpoint. Confirm the active location does not regress.
- Trigger a catch and confirm the existing pawn returns to the intended spawn point, player control returns, and guards forget the player.
- Test with no active checkpoint to verify the fallback.
- Test while inspecting and while oxygen refill is enabled.

Source: [AtlantisCheckpoint.h](../../Source/ProjectAtlantis/Public/Checkpoint/AtlantisCheckpoint.h), [AtlantisCheckpointSubsystem.h](../../Source/ProjectAtlantis/Public/Checkpoint/AtlantisCheckpointSubsystem.h), [AtlantisCaughtComponent.cpp](../../Source/ProjectAtlantis/Private/Checkpoint/AtlantisCaughtComponent.cpp).
