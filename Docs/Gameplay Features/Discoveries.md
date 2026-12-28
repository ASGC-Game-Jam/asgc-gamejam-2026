# Discoveries

Discoveries represent what the player knows about the world. They are the foundation of knowledge-based progression.

`UDiscoverySubsystem` is the source of truth for acquired knowledge. Gameplay actors own physical state; the Journal presents information. Do not introduce another Quest, Clue, or Investigation state manager.

Sources: [DiscoveryTypes.h](../../Source/ProjectAtlantis/Public/Discoveries/DiscoveryTypes.h), [DiscoverySubsystem.h](../../Source/ProjectAtlantis/Public/Discoveries/DiscoverySubsystem.h), [DiscoverySubsystem.cpp](../../Source/ProjectAtlantis/Private/Discoveries/DiscoverySubsystem.cpp).

## Authoring

The subsystem loads `/Game/ProjectAtlantis/Discoveries/DT_Discoveries` on initialization. Use this data table for all Discovery references.

| Type | Responsibility |
|---|---|
| `FDiscoveryDefinition` | Authored row. The row name is the stable Discovery ID. Contains category, title and available information. |
| `FDiscoveryInformation` | Independently unlockable information with a stable Information ID, title, description, optional image, notable flag and relationships. |
| `FDiscoveryReference` | Selects a Discovery row and one or more Information IDs to acquire. |
| `FDiscoveryState` | Runtime acquired information, reviewed-information field, and acquisition history. |
| `FDiscoveryAcquisition` | Source type, stable source ID, contributed information and Eureka inputs. |

Categories: Person, Place, Thing, Idea.

To add information, open the canonical Data Table, add or select a row, then add an Information entry with a unique ID within that row. Keep IDs stable when display text changes. Do not create a second Discovery for another detail about the same subject. The authored table is not player state.

## Acquisition

Call **Acquire Discovery From Reference** on the GameInstance's Discovery subsystem, with the authored reference, source type, and stable source ID. The C++ equivalent is `AcquireDiscoveryFromReference`. Use `AcquireDiscovery` only when the caller already has stable IDs and no authored row handle.

Source types: Pickup, Exploration, Interaction, Examination, Inspection, Dialogue, Eavesdropping, Witnessing, Eureka and Scripted. A source enum is not proof that a gameplay integration is implemented.

- Give each acquisition source a stable ID.
- Use empty Eureka inputs for every non-Eureka source.
- Acquisition requires a valid Discovery, valid nonempty Information IDs, and a nonempty source ID. Invalid data is rejected before state changes.
- Eureka acquisition additionally requires two distinct, already acquired Discovery IDs. Their order is normalized. This validates source history; it does not implement combination recipes or a Eureka UI.

| Result | Meaning |
|---|---|
| Failed | Invalid acquisition. No state change. |
| NoChange | The same source already contributed all the requested information. |
| Updated | New knowledge or a new contribution to acquisition history was recorded. |

Different sources can confirm the same information without duplicating the player's knowledge. Repeat grants from the same source do not generate new notifications.

Use these events after state changes:

- **On Discovery Acquired**: first acquisition of a Discovery.
- **On Information Unlocked**: each newly acquired Information ID, including its notable flag.
- **On Discovery State Changed**: knowledge or acquisition history changed.

Query with `HasDiscovery`, `HasInformation`, `HasAcquiredFromSource`, `GetDiscoveryState`, and `GetAcquiredDiscoveries`. The state-changed event is broader than the information-unlocked event.

## Gameplay requirements

Use **Is Requirement Satisfied** or **Is Requirement Group Satisfied** (Blueprint Pure, Atlantis | Discoveries | Requirements). The C++ types and functions are `FDiscoveryRequirement`, `FDiscoveryRequirementGroup`, `IsRequirementSatisfied` and `IsRequirementGroupSatisfied`.

A requirement selects a row in the canonical table. An empty Information ID requires general knowledge of the Discovery. A specific Information ID requires that exact unlocked information.

| Mode | Result |
|---|---|
| All | Every requirement must pass. An empty group passes. |
| Any | At least one requirement must pass. An empty group fails. |

Example: the current `PowerSystem` row contains `NoPower` and `PowerRestored`. Before the player acquires `NoPower`, a requirement for that information fails. After acquisition it passes, but `PowerRestored` still fails. An All group containing both fails; an Any group passes.

Prerequisites determine access to a gameplay action. They do not power the generator, open a door, or complete a physical puzzle. The actor performs the action and owns the result. If the player learns new information from that result, the actor registers it with the Discovery subsystem.

## Inspection

Inspection is part of Discoveries, not a separate knowledge store.

- `UAtlantisInspectorComponent` starts and ends inspection, sets up input, and manages the staged view.
- `UAtlantisInspectableComponent` marks an actor as inspectable and connects it to interaction.
- `UAtlantisInspectionComponent` handles the focused part, hold input and completion workflow.
- `UAtlantisInspectPartComponent` stores the part's `DiscoveryReference` and `DiscoverySourceId`. Set both for authored knowledge.
- `UAtlantisInspectPartFocusComponent` and `UAtlantisInspectPresentationComponent` handle focus and presentation.

On completion the part requests acquisition using source type Inspection. A configured part is complete only after that specific source has contributed all referenced information. Acquiring the same information through a different source does not finish the inspection. A failed acquisition does not mark the part complete. Unconfigured parts retain a temporary local completion flag for prototype use.

Existing Blueprint names can still use the old Inspect Discovery naming. The engine redirects in [DefaultEngine.ini](../../Config/DefaultEngine.ini) map the old native class and API to `UAtlantisInspectionComponent`. Recompile and validate affected Blueprint assets in the editor after migration.

## Implementation status

The acquisition foundation, inspection integration and requirement evaluation are on main ([#140](https://github.com/ASGC-Game-Jam/asgc-gamejam-2026/issues/140), [#791](https://github.com/ASGC-Game-Jam/asgc-gamejam-2026/pull/791), [#793](https://github.com/ASGC-Game-Jam/asgc-gamejam-2026/pull/793), [#797](https://github.com/ASGC-Game-Jam/asgc-gamejam-2026/pull/797)). Knowledge-based puzzle integration remains part of [#190](https://github.com/ASGC-Game-Jam/asgc-gamejam-2026/issues/190).

The current Journal subsystem still contains the legacy investigation entry and objective presentation APIs. Do not author new knowledge in that model. Journal migration, inventory quantities, authored Eureka recipes, review-state changes, remaining acquisition integrations and save/load are separate work. `SaveGame` properties on the state structs do not mean persistence has been implemented. The subsystem clears state on deinitialization; it is not a network-replicated store.

## Verification

Run `Automation RunTests Atlantis.Discoveries.Subsystem` from the editor console or use the [Automated Tests guide](../Tools%20and%20Testing/Automated%20Tests.md). The source specs cover acquisition, distinct sources, events, Eureka input validation, and requirements. The `L_DiscoveriesTest` level contains the PowerSystem test setup; verify the false-to-true requirement transition and the separate physical actor response in PIE. Do not treat passing subsystem specs alone as a playable investigation or save/load test.
