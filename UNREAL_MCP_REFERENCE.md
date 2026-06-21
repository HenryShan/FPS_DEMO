# Unreal MCP and Project Reference

Last checked: 2026-06-21

## MCP Connection

- Config file: `.vscode/mcp.json`
- Server name: `unreal-mcp`
- Transport: HTTP
- URL: `http://127.0.0.1:8000/mcp`
- Initialize succeeded with protocol version `2025-06-18`.
- Server capabilities reported:
  - `tools`
  - `resources`
- `resources/list` returned no resources.
- `resources/templates/list` is not supported by this server.

## Exposed MCP Tools

Top-level tools:

- `list_toolsets`
  - Lists available toolsets.
- `describe_toolset`
  - Input: `toolset_name`
  - Describes a toolset and its tool schemas.
- `call_tool`
  - Inputs:
    - `toolset_name` optional
    - `tool_name`
    - `arguments`
  - Calls either a top-level tool or a tool inside a toolset.

Available toolsets:

- `ToolsetRegistry.AgentSkillToolset`
  - Description: tools for listing, reading, creating, and updating AgentSkills.
  - Tools:
    - `ListSkills`
      - Input: empty object
      - Output: dictionary of skill path to description
      - Current result: empty dictionary
    - `GetSkills`
      - Input: `skillPaths: string[]`
      - Output: dictionary of skill path to details
    - `CreateSkill`
      - Inputs: `folderPath`, `assetName`, `description`, `details.instructions`
      - Requires explicit user approval before use.
    - `UpdateSkill`
      - Inputs: `skillPath`, `description`, `details.instructions`
      - Requires explicit user approval before use.

Important limitation:

- No direct Unreal Editor map, actor, component, blueprint, asset, or character-editing toolset is currently exposed through this MCP endpoint.
- Current MCP can confirm connection and manage AgentSkill assets only.
- For actual map or character changes, use local files, C++ changes, Unreal commandlets/scripts, or a richer Unreal MCP toolset if one becomes exposed later.

## Project Defaults

- Engine version: UE `5.8`
- Project file: `FPS_DEMO.uproject`
- Enabled MCP-related plugins:
  - `MCPClientToolset`
  - `ModelContextProtocol`
  - `RemoteControl`
- Default editor startup map:
  - `/Game/FirstPerson/Lvl_FirstPerson.Lvl_FirstPerson`
- Default game map:
  - `/Game/FirstPerson/Lvl_FirstPerson.Lvl_FirstPerson`
- Default game mode:
  - `/Game/FirstPerson/Blueprints/BP_FirstPersonGameMode.BP_FirstPersonGameMode_C`

## Maps

- `/Game/FirstPerson/Lvl_FirstPerson`
  - File: `Content/FirstPerson/Lvl_FirstPerson.umap`
- `/Game/Variant_Horror/Lvl_Horror`
  - File: `Content/Variant_Horror/Lvl_Horror.umap`
- `/Game/Variant_Shooter/Lvl_Shooter`
  - File: `Content/Variant_Shooter/Lvl_Shooter.umap`

## Character and Controller Assets

FirstPerson:

- Character BP: `/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter`
- GameMode BP: `/Game/FirstPerson/Blueprints/BP_FirstPersonGameMode`
- PlayerController BP: `/Game/FirstPerson/Blueprints/BP_FirstPersonPlayerController`
- FP anim BP: `/Game/FirstPerson/Anims/ABP_FP_Copy`

Shooter:

- Character BP: `/Game/Variant_Shooter/Blueprints/BP_ShooterCharacter`
- GameMode BP: `/Game/Variant_Shooter/Blueprints/BP_ShooterGameMode`
- PlayerController BP: `/Game/Variant_Shooter/Blueprints/BP_ShooterPlayerController`
- FP pistol anim BP: `/Game/Variant_Shooter/Anims/ABP_FP_Pistol`
- FP weapon anim BP: `/Game/Variant_Shooter/Anims/ABP_FP_Weapon`
- TP pistol anim BP: `/Game/Variant_Shooter/Anims/ABP_TP_Pistol`
- TP rifle anim BP: `/Game/Variant_Shooter/Anims/ABP_TP_Rifle`

Horror:

- Character BP: `/Game/Variant_Horror/Blueprints/BP_HorrorCharacter`
- GameMode BP: `/Game/Variant_Horror/Blueprints/BP_HorrorGameMode`
- PlayerController BP: `/Game/Variant_Horror/Blueprints/BP_HorrorPlayerController`

## Input Assets

Common:

- `/Game/Input/IMC_Default`
- `/Game/Input/IMC_MouseLook`
- `/Game/Input/Actions/IA_Jump`
- `/Game/Input/Actions/IA_Look`
- `/Game/Input/Actions/IA_MouseLook`
- `/Game/Input/Actions/IA_Move`

Shooter:

- `/Game/Variant_Shooter/Input/IMC_Weapons`
- `/Game/Variant_Shooter/Input/Actions/IA_Shoot`
- `/Game/Variant_Shooter/Input/Actions/IA_SwapWeapon`

Horror:

- `/Game/Variant_Horror/Input/IMC_Horror`
- `/Game/Variant_Horror/Input/IA_Sprint`

## C++ Entry Points

Base first-person framework:

- `Source/FPS_DEMO/FPS_DEMOCharacter.h`
- `Source/FPS_DEMO/FPS_DEMOCharacter.cpp`
- `Source/FPS_DEMO/FPS_DEMOPlayerController.h`
- `Source/FPS_DEMO/FPS_DEMOPlayerController.cpp`
- `Source/FPS_DEMO/FPS_DEMOGameMode.h`
- `Source/FPS_DEMO/FPS_DEMOGameMode.cpp`

Shooter variant:

- `Source/FPS_DEMO/Variant_Shooter/ShooterCharacter.h`
- `Source/FPS_DEMO/Variant_Shooter/ShooterCharacter.cpp`
- `Source/FPS_DEMO/Variant_Shooter/ShooterPlayerController.h`
- `Source/FPS_DEMO/Variant_Shooter/ShooterPlayerController.cpp`
- `Source/FPS_DEMO/Variant_Shooter/ShooterGameMode.h`
- `Source/FPS_DEMO/Variant_Shooter/ShooterGameMode.cpp`

Horror variant:

- `Source/FPS_DEMO/Variant_Horror/HorrorCharacter.h`
- `Source/FPS_DEMO/Variant_Horror/HorrorCharacter.cpp`
- `Source/FPS_DEMO/Variant_Horror/HorrorPlayerController.h`
- `Source/FPS_DEMO/Variant_Horror/HorrorPlayerController.cpp`
- `Source/FPS_DEMO/Variant_Horror/HorrorGameMode.h`
- `Source/FPS_DEMO/Variant_Horror/HorrorGameMode.cpp`

## Animation Movement Assets

Low-speed walk candidates:

- `/Game/Characters/Mannequins/Anims/Unarmed/Walk/*`
- `/Game/Characters/Mannequins/Anims/Pistol/Walk/*`
- `/Game/Characters/Mannequins/Anims/Rifle/Walk/*`

Original default-speed jog candidates:

- `/Game/Characters/Mannequins/Anims/Unarmed/Jog/*`
- `/Game/Characters/Mannequins/Anims/Pistol/Jog/*`
- `/Game/Characters/Mannequins/Anims/Rifle/Jog/*`

Unarmed blendspace:

- `/Game/Characters/Mannequins/Anims/Unarmed/BS_Idle_Walk_Run`

## Practical Notes

- Prefer C++ or editor scripting for reliable changes.
- Avoid manual binary edits to `.umap` and `.uasset` files.
- Current MCP endpoint does not reduce actor/map query calls because it does not expose actor/map APIs.
- If new Unreal toolsets appear later, call `list_toolsets` first and update this file before using them.
