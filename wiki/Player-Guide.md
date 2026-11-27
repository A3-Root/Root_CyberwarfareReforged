# Player Guide

## Tools

Hacking tools work on a laptop that has them installed (tools directory, default `/network/tools`, in the shell PATH) or with a flash drive holding `/hackerman` mounted (the programs are in `/opt/hackerman` while it is mounted). In an AER SSH session the operator's tools count.

## Commands

| Command | Syntax |
|---|---|
| guide | `guide` |
| devices | `devices <doors\|lights\|drones\|files\|custom\|gps\|vehicles\|powergrids\|all> [id]` |
| door | `door <BuildingID> <DoorID\|a> <open\|close\|lock\|unlock\|lockopen\|lockclosed>` |
| light | `light <LightID\|a> <on\|off>` |
| changedrone | `changedrone <DroneID\|a> <west\|east\|guer\|civ>` |
| disabledrone | `disabledrone <DroneID\|a>` |
| download | `download <DatabaseID>` (saved to `/Files/`) |
| custom | `custom <DeviceID> <activate\|deactivate>` |
| gpstrack | `gpstrack <TrackerID\|Identifier>` |
| vehicle | `vehicle <VehicleID> <battery\|speed\|brakes\|lights\|engine\|alarm> <value>` |
| powergrid | `powergrid <GridID> <on\|off\|overload>` |
| netscan | `netscan [export]` (export: `/Files/netscan.txt`) |
| hackssh | `hackssh <user@host> <password>`, `hackssh status`, `hackssh exit` |

`<command> help` or `-h` prints the manual. Ids also take the 8 character identifier code. A granting code gives the laptop access for the identifier grant time (setting); with the setting on it needs a network connection.

## Power

Operations cost battery Wh (settings, or per device). Cost and battery are shown with a y/n question. Laptops on external power do not drain. The laptop the device is linked to pays, else the operator.

## Vehicles

- battery: fuel 0-100 %, above 100 destroys the vehicle.
- speed: adds km/h along the vehicle's heading.
- brakes: decelerates by the value (m/s2) until stopped, land vehicles only.
- lights, engine: on / off, optional toggle limit and cooldown.
- alarm: hazard lights and tone for the given seconds.

## Remote Access

`hackssh` or the Remote Access app checks the route, the target's power, its remote access setting and the account password (AER rules). While connected, the target's device access is usable from the operator's laptop. Attempts are written to the target's `/var/log/auth.log`. The session closes when the target becomes unreachable or after the idle time.

## Desktop

- Hackerman: categories in the side bar, device list, action buttons, "By identifier", network scan, GPS view of tracked markers. Costed actions ask Yes / No.
- Remote Access: host, user, password, Connect / Disconnect / Status.
- Cipher: encrypts or decrypts text with the AER ciphers.

## Items

- GPS Tracker (olive magnetic puck, 1 slot, 0.02 kg): inventory Use > plant on the nearest vehicle or person within 4 m (registers a public tracker), or sweep for trackers within 6 m (chance per setting, higher while carrying a tracker).
- Rubber Ducky (black flash drive with a yellow duck logo, 1 slot, 0.02 kg): AER flash drive; inserted, it creates the Rubber Ducky account (settings) on the computer.
