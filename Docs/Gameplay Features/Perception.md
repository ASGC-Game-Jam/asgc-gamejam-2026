# Legacy Perception Evaluator

The original `FStateTreePerceptionEvaluator` remains in the source for compatibility. It is not the evaluator used by `ST_Enemy`.

Use [Guard Detection](./Guard%20Detection.md) to configure the current detection system and [Guard Patrol & Search](./Guard%20Patrol%20%26%20Search.md) to configure guard behaviour.

The old evaluator put its sight meter, instant detection radius and hysteresis inside the State Tree. The current implementation uses `UAtlantisDetectionComponent` on the enemy controller, with `FAtlantisStateTreeDetectionEvaluator` reading its outputs. It supports 3D distance, crouching, concealment, and search state.

Do not run both evaluators on the same guard.
