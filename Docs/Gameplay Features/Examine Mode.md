# Examine Mode

Examine Mode and close-up Inspection are related gameplay concepts, not interchangeable implementations.

The existing camera prototype lives in `BP_AtlantisPlayerCharacter`. Its exported graph includes `Toggle Examine Mode Camera`, `FirstPersonCamera`, and `ThirdPersonCamera`. The original Jump-input, line-trace and sphere-overlap iterations were experiments. Do not use those iterations as instructions for the current interaction system.

The current close-up Inspection flow is implemented in C++ under `Source/ProjectAtlantis/Public/Discoveries/Inspection/` and its Private counterpart. It starts through the [interaction system](./Interaction.md), manages its own input and presentation, and can acquire information from individual inspection parts.

See [Discoveries](./Discoveries.md#inspection) for the supported knowledge acquisition contract. A camera switch, overlap or trace by itself does not register knowledge.

The old prototype does not establish that photo-based Examine Mode is complete. Confirm the implemented behaviour against the current play sequence and [#463](https://github.com/ASGC-Game-Jam/asgc-gamejam-2026/issues/463) before documenting it as a supported gameplay feature.
