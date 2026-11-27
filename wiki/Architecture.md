# Architecture

Scripts: `Scripts/Game/ROOT_RCW/`.

| Folder | Content |
|---|---|
| Core | `ROOT_RCW_Registry` (devices, stations, codes, grants, Remote Access sessions, cleanup), `ROOT_RCW_Access`, `ROOT_RCW_Power`, `ROOT_RCW_Tools`, `ROOT_RCW_Ref`, game start / end |
| Devices | doors, lights, vehicles, power grid, custom, database, GPS, items, Remote Access, operations (`ROOT_RCW_Ops`), listings |
| Commands | terminal programs on `ROOT_AER_Command`, registered with every AER command registry |
| UI | desktop apps (`ROOT_AER_App`), server requests (`ROOT_AER_GuiCommand`), inventory Use |
| Editor | Game Master context action, forms on the AER Game Master dialog, server actions |
| World | World Editor components |
| Net | `SCR_PlayerController` RPCs, state for joining players |
| API | `ROOT_RCW_API` |

## Locality

- Server: registry, access, power, every device effect, GPS runs, Game Master actions.
- All machines: door locks (lock list sent to every player and to joining players) and light states (applied on each machine).
- Owning client: GPS markers (local map markers), desktop apps, Game Master forms.
- SP / listen host: messages are handled directly. Dedicated server: no UI.

## Notes

- Models: `Assets/ROOT_RCW/Source/build_models.py` (Blender; `blender --background --factory-startup --python Assets/ROOT_RCW/Source/build_models.py [-- rubberducky gps]`), FBX imported by Workbench. Duck logo texture: `tools/gen_textures.py`; `tools/rebuild_assets.sh` imports missing .xob / .edds. Material slots use AER material names; the prefabs assign the AER .emat files.
- Entities are referenced by position and prefab (`ROOT_RCW_Ref`) so terrain objects work on every machine.
- The registry lives for the mission; it is not saved.
- `Configs/EntityCatalog`, `Configs/Editor/ActionLists/Context/TempEdit.conf` and `Prefabs/Editor/Modes/EditorModeEdit.et` replace the AER overrides and include their entries; `tools/sync_catalogs.py` rebuilds the catalogs from AER.
