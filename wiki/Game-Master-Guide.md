# Game Master Guide

Right click > **Cyber Warfare...** works on the selected / hovered objects and the cursor position. Add actions take a radius around the cursor: 0 uses the matching selected objects, else the match nearest to the cursor within 30 m (terrain buildings and lamps cannot be selected); above 0 registers every match in the radius. Laptop actions use the selected laptops, else the laptop nearest to the cursor within 30 m.

| Action | Targets | Fields |
|---|---|---|
| Add hacking tools | laptops, flash drives | tools directory, debug backdoor |
| Remove hacking tools | laptops | - |
| Register hackable laptop | laptops | name |
| Add hackable doors | buildings | radius, name, start state, access, location, cost |
| Add hackable lights | lights | radius, name, access, location, cost |
| Add hackable vehicle / drone | vehicles | radius, name, drone, access, location, cost, controls, limits |
| Add database file | none or object | file name, content, seconds, virtual size, encryption, key, custom device run after download, access |
| Add GPS tracker | vehicles, characters, objects | time, frequency, last ping, marker, retrack, hidden, factions, access, cost |
| Add power grid | generators | radius or area at the cursor, overload, explosion prefab, excluded prefabs, access, cost |
| Add custom device | objects | effects on activate / deactivate, spawn prefab, access, location, cost |
| Device access | devices on the selection, else near the cursor | access, replace |
| Copy device links | - | from laptop, to laptop, replace |
| Device identifiers | devices on the selection or near the cursor, else all | list, new code (* = random), grants, revoke |
| Hidden GPS trackers | - | list, ids to unhide |
| Remove hackable devices | devices on the selection, else near the cursor | type |
| Clear broken device links | - | - |
| Power costs and settings | - | numeric settings |
| Cipher | - | mode, algorithm, key, text (result in the notification) |

Access: Public (all laptops), Public future laptops only (laptops registered now are excluded), No access yet, or Linked to one laptop. The laptop list shows registered laptops, or every computer when the setting says so.

Placeable: Cyber Warfare System module, GPS Tracker, Rubber Ducky.
