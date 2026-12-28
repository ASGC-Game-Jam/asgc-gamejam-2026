# Tutorial tips

Tutorial input tips display a key for an authored Enhanced Input action.

`BP_AtlantisTextRenderer` (Core/UI) supplies the text-renderer base.

`BP_AtlantisInputTip` (Placeables/Tips) inherits from it. Set the instance's Input Action property. Its RefreshText graph queries keys mapped to that action and filters for the current input type. Input-method changes trigger a refresh.

Limitations:

Gamepad keys use the engine's generic names (for example "Gamepad Face Button Bottom"). A future improvement could be displaying icons instead of button names.

Test both keyboard and gamepad input in PIE. Runtime control rebinding is not established by the exported graph; validate it before promising that tips refresh for every remap.