# World Editor Guide

| Component / prefab | Use |
|---|---|
| `ROOT_RCW_LaptopComponent` | on an AER computer: registers it as a hackable laptop, installs the tools (directory, backdoor) |
| `ROOT_RCW_HackableComponent` | on any object: registers it with its device setup |
| `Prefabs/ROOT_RCW/Systems/ROOT_RCW_Module.et` | registers named objects and / or every matching object in its radius with its device setup |
| `Prefabs/ROOT_RCW/Systems/ROOT_RCW_SystemModule.et` | mission settings (first module placed is active) |
| `Prefabs/ROOT_RCW/Items/ROOT_RCW_GpsTracker.et` | GPS tracker item |
| `Prefabs/ROOT_RCW/Items/ROOT_RCW_Rubberducky.et` | Rubber Ducky flash drive |

Device setup: type, name, public, future only, linked laptop entity names, location, cost, identifier, grants, door start state, vehicle controls and limits, database content / time / virtual size / encryption / key / custom device, custom effects and prefab, GPS time / frequency / last ping / marker / retrack / hidden / factions, power grid radius / overload / explosion / excluded prefabs.

Registration runs on the server 2 s after mission start (laptops 1.5 s).

Mission header: `m_ROOT_RCW_Settings` (see [Settings](Settings.md)).
