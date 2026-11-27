# Root's Cyber Warfare Reforged

Official port of Root's Cyber Warfare from Arma 3 to Arma Reforger by its lead developer. Hack doors, lights, vehicles, drones, databases, custom devices, GPS trackers and power grids from laptops of [Advanced Equipment Reforged](https://github.com/A3-Root/Advanced-Equipment-Reforged) (AER), through the armaOS terminal or the desktop.

## Requirements

- Advanced Equipment Reforged

## Features

- 8 device types: building doors, lights, drones, vehicles, databases, custom devices, GPS trackers, power grids.
- Terminal tools: `guide`, `devices`, `door`, `light`, `changedrone`, `disabledrone`, `download`, `custom`, `gpstrack`, `vehicle`, `powergrid`, `netscan`, `hackssh`. `<command> help` prints the manual.
- Desktop apps: Hackerman (all device types, network scan, GPS view), Remote Access, Cipher.
- Battery cost per operation (Wh) with a y/n confirmation. The laptop the device is linked to pays, else the operator.
- Access: links to laptops, public devices (optionally future laptops only), 8 character identifier codes that grant access.
- Remote Access (`hackssh`): a remote laptop's device access becomes usable from the operator's laptop.
- Tools on a laptop (tools directory added to the shell PATH) or on a flash drive (`/hackerman`, installed while mounted).
- GPS tracker item (plant / sweep from the inventory) and Rubber Ducky flash drive (creates a login).
- Game Master: "Cyber Warfare..." context action with every setup action.
- World Editor: laptop, hackable object and area module components; RCW System module for settings.
- Script API: `ROOT_RCW_API`.

## Quick start

1. Game Master: right click a laptop > Cyber Warfare... > Add hacking tools.
2. Right click near a building > Cyber Warfare... > Add hackable doors (Nearest to cursor).
3. On the laptop: `devices all`, then `door <BuildingID> a lock`.

## Documentation

- [Player Guide](wiki/Player-Guide.md)
- [Game Master Guide](wiki/Game-Master-Guide.md)
- [World Editor Guide](wiki/World-Editor-Guide.md)
- [API Reference](wiki/API-Reference.md)
- [Settings](wiki/Settings.md)
- [Architecture](wiki/Architecture.md)

## License

Arma Public License - Share Alike (APL-SA). See [LICENSE](LICENSE).

## Credits

- Root - development
- Mister Adrian - original Cyber Warfare mod
- 77th JSOC - testing and feedback
