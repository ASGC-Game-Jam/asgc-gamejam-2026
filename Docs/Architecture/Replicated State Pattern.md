# Replicated State Pattern

Replicated gameplay state is server-authoritative. UI, audio and effects read the state and subscribe to its change events rather than maintaining separate copies.

## Current implementation

| Owner | Replicated state | Change events |
|---|---|---|
| `AAtlantisPlayerState` | BallastState, TraversalMode, EquippedItems | OnBallastChanged, OnTraversalModeChanged, OnEquippedItemsChanged |
| `UAtlantisOxygenComponent` | OxygenCapacity, AllocatedOxygen, CurrentOxygen, bCriticalOxygen | OnOxygenCapacityChanged, OnAllocatedOxygenChanged, OnCurrentOxygenChanged, OnCriticalOxygenChanged |

Oxygen is a component on the PlayerState, not a set of properties on the PlayerState itself. Access it through `GetOxygenComponent()`. Allocated oxygen is reserved for ballast; available oxygen is current oxygen minus the reservation, clamped to zero.

Relevant source: [PlayerState header](../../Source/ProjectAtlantis/Public/Core/AtlantisPlayerState.h), [PlayerState implementation](../../Source/ProjectAtlantis/Private/Core/AtlantisPlayerState.cpp), [Oxygen header](../../Source/ProjectAtlantis/Public/Core/AtlantisOxygenComponent.h), [Oxygen implementation](../../Source/ProjectAtlantis/Private/Core/AtlantisOxygenComponent.cpp).

## State, notification and presentation

1. Declare private state with `ReplicatedUsing = OnRep_X`, an explicit default, and read-only Blueprint access if needed.
2. Register the property in `GetLifetimeReplicatedProps` with `DOREPLIFETIME`.
3. Expose a getter and an authority-guarded setter or supported request function. The setter validates the change, writes the new value, then invokes the notification on the server. Replication writes the value on clients and invokes the RepNotify.
4. Implement the RepNotify as a `UFUNCTION`. It receives the previous value if the declared signature takes it. Use it to broadcast the relevant change event.
5. Bind consumers to the change event and read the current state immediately after binding. The initial value may match the class default, and earlier events may have fired before the consumer existed.
6. Unbind when the consumer is destroyed or changes its source.

Do not bind UI directly to a RepNotify or write replicated properties from a widget. Use a server RPC as the request path when a client needs the authority to perform a change. Use individual events or group closely related state together, as with ballast. Do not use a global state-changed event for unrelated properties.

## Example: oxygen

```cpp
#include "Core/AtlantisPlayerState.h"
#include "Core/AtlantisOxygenComponent.h"

// Read current replicated state.
if (UAtlantisOxygenComponent* Oxygen = PlayerState->GetOxygenComponent())
{
	const float Capacity = Oxygen->GetOxygenCapacity();
	const float Current = Oxygen->GetCurrentOxygen();
	const float Available = Oxygen->GetAvailableOxygen();
}
```

In a Blueprint, get the PlayerState, cast to AtlantisPlayerState, then call Get Oxygen Component. Bind to On Current Oxygen Changed, On Oxygen Capacity Changed, On Allocated Oxygen Changed or On Critical Oxygen Changed as needed.

Use `RestoreOxygen(Amount, bRestoreFullFlag)` for a refill on the authority. Use `RequestOxygen`, the allocation functions and the capacity functions for their respective operations. Do not set Current Oxygen or Allocated Oxygen directly. The component owns validation and threshold notifications.

## Lifetime

PlayerState survives pawn replacement. `CopyProperties` copies the three PlayerState properties and calls `UAtlantisOxygenComponent::CopyStateTo` for the oxygen state. These assignments do not represent gameplay changes and do not emit change notifications. Consumers must bind and read again after changing state owners.

The current PlayerState sets NetUpdateFrequency to 10 Hz. Do not apply that setting to every replicated actor by default.

Do not assume properties replicated independently arrive in a fixed order. Group dependent values in a struct when they must be interpreted atomically. Use RPCs for transient actions, rather than trying to turn every event into replicated state. Large, frequently changing collections may require a dedicated replication strategy.

## Verification

- Verify state on the authority and a client.
- Verify a listen-server host receives the same notifications as clients.
- Verify consumers display the initial state before the first change.
- Verify invalid and repeated requests behave as intended.
- Verify pawn replacement or travel only for state that is designed to survive it.

See [Choosing a Gameplay Class](./Choosing%20a%20Gameplay%20Class.md) for state ownership, [Game Framework Classes](./Game%20Framework%20Classes.md) for the project's framework, and [Epic's replication documentation](https://dev.epicgames.com/documentation/en-us/unreal-engine/replicate-actor-properties-in-unreal-engine) for engine-level behaviour.
