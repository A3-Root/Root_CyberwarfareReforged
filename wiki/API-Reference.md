# API Reference

`ROOT_RCW_API`, server only. Device rows are `ROOT_RCW_Device`; their fields can be changed after adding.

## Laptops

- `bool AddHackingTools(IEntity device, string path = "", bool backdoor = false)` - laptop or flash drive
- `bool RemoveHackingTools(IEntity laptop)`
- `bool RegisterLaptop(IEntity laptop, string name = "")`
- `string LaptopKey(IEntity laptop)`

## Devices

- `ROOT_RCW_Device AddDoors(IEntity building, string name = "", int startState = -1)`
- `ROOT_RCW_Device AddLight(IEntity light, string name = "")`
- `ROOT_RCW_Device AddVehicle(IEntity vehicle, bool drone = false, string name = "")`
- `ROOT_RCW_Device AddDatabase(IEntity host, string fileName, string content, int seconds = 5, string virtualSize = "", int encryption = 0, string key = "", int execCustom = -1)`
- `ROOT_RCW_Device AddCustomDevice(IEntity e, string name, int onEffect = 0, int offEffect = 0, ResourceName prefab = "")`
- `ROOT_RCW_Device AddGpsTracker(IEntity target, string name = "", float trackTime = 60, float frequency = 5, float lastPing = 30, string marker = "", bool retrack = true, bool hidden = false)`
- `ROOT_RCW_Device AddPowerGrid(IEntity generator, string name = "", float radius = 100, bool overload = true, ResourceName explosion = "", array<string> excludedPrefabs = null)`
- `void SetGridArea(ROOT_RCW_Device d, vector center, float a, float b, float angle, bool rect)`
- `ROOT_RCW_Device Find(int type, int id)`, `FindByEntity(IEntity e, int type = 0)`, `void Remove(ROOT_RCW_Device d)`

Types `ROOT_RCW_EType`: DOOR 1, LIGHT 2, DRONE 3, DATABASE 4, CUSTOM 5, GPS 6, VEHICLE 7, POWERGRID 8. Door states `ROOT_RCW_EDoorState`. Custom effects `ROOT_RCW_ECustomEffect`.

## Access

- `bool LinkDevice(ROOT_RCW_Device d, notnull array<IEntity> laptops, bool replace = false)`
- `void SetPublic(ROOT_RCW_Device d, bool isPublic, bool futureOnly = false)`
- `bool SetDeviceIdentifier(ROOT_RCW_Device d, string code, bool grants = true)`, `void RevokeIdentifier(ROOT_RCW_Device d)`

## Effects

- `int SetDoorState(IEntity building, int door, int state)`, `bool GetDoorState(IEntity building, int door, out bool open, out bool locked)`
- `void SetLight(IEntity light, bool on)`
- `void TriggerCustom(ROOT_RCW_Device d, bool activate)`
- `string PowerGrid(ROOT_RCW_Device d, string action)` - on, off, overload
- `bool SetNumber(string key, float value)` - setting keys in [Settings](Settings.md)

## Events

- `GetOnRegistered()` - `(ROOT_RCW_Device device)`
- `GetOnCustomDevice()` - `(ROOT_RCW_Device device, bool activated, int playerId)`
- `GetOnDatabaseDownloaded()` - `(ROOT_RCW_Device device, ROOT_AER_ComputerComponent computer, int playerId)`
- `GetOnConsumePower()` - `(ROOT_AER_ComputerComponent payer, float wh)`
- `GetOnTracker()` - `(ROOT_RCW_Device device, vector position, bool active)`
- `GetOnDoorChanged()` - `(ROOT_RCW_Device device, int door, int state)`

Subscribers are cleared at game end.

## Example

```c
ROOT_RCW_Device d = ROOT_RCW_API.AddDoors(building);
array<IEntity> laptops = {laptop};
ROOT_RCW_API.LinkDevice(d, laptops);
ROOT_RCW_API.AddHackingTools(laptop);
ROOT_RCW_API.GetOnCustomDevice().Insert(OnCustom);
```
