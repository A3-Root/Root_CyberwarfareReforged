void ROOT_RCW_DeviceInvoker(ROOT_RCW_Device device);
typedef func ROOT_RCW_DeviceInvoker;
void ROOT_RCW_CustomInvoker(ROOT_RCW_Device device, bool activated, int playerId);
typedef func ROOT_RCW_CustomInvoker;
void ROOT_RCW_DownloadInvoker(ROOT_RCW_Device device, ROOT_AER_ComputerComponent computer, int playerId);
typedef func ROOT_RCW_DownloadInvoker;
void ROOT_RCW_PowerInvoker(ROOT_AER_ComputerComponent payer, float wh);
typedef func ROOT_RCW_PowerInvoker;
void ROOT_RCW_TrackerInvoker(ROOT_RCW_Device device, vector position, bool active);
typedef func ROOT_RCW_TrackerInvoker;
void ROOT_RCW_DoorInvoker(ROOT_RCW_Device device, int door, int state);
typedef func ROOT_RCW_DoorInvoker;

//! Public script API of Root's Cyber Warfare Reforged. Every function runs on the server (authority) and
//! returns null / false on clients. Devices are ROOT_RCW_Device rows; their fields may be changed after adding.
class ROOT_RCW_API
{
	protected static ref ScriptInvokerBase<ROOT_RCW_DeviceInvoker> s_OnRegistered;
	protected static ref ScriptInvokerBase<ROOT_RCW_CustomInvoker> s_OnCustom;
	protected static ref ScriptInvokerBase<ROOT_RCW_DownloadInvoker> s_OnDownloaded;
	protected static ref ScriptInvokerBase<ROOT_RCW_PowerInvoker> s_OnConsumePower;
	protected static ref ScriptInvokerBase<ROOT_RCW_TrackerInvoker> s_OnTracker;
	protected static ref ScriptInvokerBase<ROOT_RCW_DoorInvoker> s_OnDoor;

	// Events -----------------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	static ScriptInvokerBase<ROOT_RCW_DeviceInvoker> GetOnRegistered()
	{
		if (!s_OnRegistered)
			s_OnRegistered = new ScriptInvokerBase<ROOT_RCW_DeviceInvoker>();

		return s_OnRegistered;
	}

	//------------------------------------------------------------------------------------------------
	//! Custom device activated or deactivated (terminal, desktop, download trigger or API).
	static ScriptInvokerBase<ROOT_RCW_CustomInvoker> GetOnCustomDevice()
	{
		if (!s_OnCustom)
			s_OnCustom = new ScriptInvokerBase<ROOT_RCW_CustomInvoker>();

		return s_OnCustom;
	}

	//------------------------------------------------------------------------------------------------
	static ScriptInvokerBase<ROOT_RCW_DownloadInvoker> GetOnDatabaseDownloaded()
	{
		if (!s_OnDownloaded)
			s_OnDownloaded = new ScriptInvokerBase<ROOT_RCW_DownloadInvoker>();

		return s_OnDownloaded;
	}

	//------------------------------------------------------------------------------------------------
	static ScriptInvokerBase<ROOT_RCW_PowerInvoker> GetOnConsumePower()
	{
		if (!s_OnConsumePower)
			s_OnConsumePower = new ScriptInvokerBase<ROOT_RCW_PowerInvoker>();

		return s_OnConsumePower;
	}

	//------------------------------------------------------------------------------------------------
	//! Tracking run started (active true) or ended (false).
	static ScriptInvokerBase<ROOT_RCW_TrackerInvoker> GetOnTracker()
	{
		if (!s_OnTracker)
			s_OnTracker = new ScriptInvokerBase<ROOT_RCW_TrackerInvoker>();

		return s_OnTracker;
	}

	//------------------------------------------------------------------------------------------------
	static ScriptInvokerBase<ROOT_RCW_DoorInvoker> GetOnDoorChanged()
	{
		if (!s_OnDoor)
			s_OnDoor = new ScriptInvokerBase<ROOT_RCW_DoorInvoker>();

		return s_OnDoor;
	}

	static void InvokeRegistered(ROOT_RCW_Device d) { if (s_OnRegistered) s_OnRegistered.Invoke(d); }
	static void InvokeCustom(ROOT_RCW_Device d, bool on, int playerId) { if (s_OnCustom) s_OnCustom.Invoke(d, on, playerId); }
	static void InvokeDownloaded(ROOT_RCW_Device d, ROOT_AER_ComputerComponent c, int playerId) { if (s_OnDownloaded) s_OnDownloaded.Invoke(d, c, playerId); }
	static void InvokeConsumePower(ROOT_AER_ComputerComponent c, float wh) { if (s_OnConsumePower) s_OnConsumePower.Invoke(c, wh); }
	static void InvokeTracker(ROOT_RCW_Device d, vector p, bool active) { if (s_OnTracker) s_OnTracker.Invoke(d, p, active); }
	static void InvokeDoorChanged(ROOT_RCW_Device d, int door, int state) { if (s_OnDoor) s_OnDoor.Invoke(d, door, state); }

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		s_OnRegistered = null;
		s_OnCustom = null;
		s_OnDownloaded = null;
		s_OnConsumePower = null;
		s_OnTracker = null;
		s_OnDoor = null;
	}

	// Laptops ----------------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	//! Installs the hacking tools on a computer (path empty = setting) or on a flash drive (/hackerman).
	static bool AddHackingTools(IEntity device, string path = "", bool backdoor = false)
	{
		if (!Replication.IsServer() || !device)
			return false;

		string reason;
		ROOT_AER_ComputerComponent c = ROOT_AER_ComputerComponent.Of(device);
		if (c)
			return ROOT_RCW_Tools.Install(c, path, backdoor, reason);

		return ROOT_RCW_Tools.InstallOnDrive(ROOT_AER_UsbDriveComponent.Of(device), reason);
	}

	//------------------------------------------------------------------------------------------------
	static bool RemoveHackingTools(IEntity laptop)
	{
		return Replication.IsServer() && ROOT_RCW_Tools.Remove(ROOT_AER_ComputerComponent.Of(laptop));
	}

	//------------------------------------------------------------------------------------------------
	//! Registers a computer as a hackable laptop (station) with a display name (empty = hostname).
	static bool RegisterLaptop(IEntity laptop, string name = "")
	{
		ROOT_AER_ComputerComponent c = ROOT_AER_ComputerComponent.Of(laptop);
		if (!Replication.IsServer() || !c)
			return false;

		ROOT_RCW_Station s = ROOT_RCW_Registry.Get().GetStation(c, true);
		if (!name.IsEmpty())
			s.m_sName = name;

		return true;
	}

	//------------------------------------------------------------------------------------------------
	static string LaptopKey(IEntity laptop)
	{
		return ROOT_RCW_Registry.KeyOf(ROOT_AER_ComputerComponent.Of(laptop));
	}

	// Devices ----------------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	protected static ROOT_RCW_Device AddBase(int type, IEntity e, string name, string fallback)
	{
		if (!Replication.IsServer())
			return null;

		ROOT_RCW_Device existing = ROOT_RCW_Registry.Get().FindByEntity(type, e);
		if (e && existing)
			return existing;

		if (name.IsEmpty())
			name = DisplayName(e, fallback);

		return ROOT_RCW_Registry.Get().Add(type, e, name);
	}

	//------------------------------------------------------------------------------------------------
	static string DisplayName(IEntity e, string fallback)
	{
		if (!e)
			return fallback;

		ROOT_AER_DeviceComponent d = ROOT_AER_DeviceComponent.Of(e);
		if (d)
			return d.GetDeviceName();

		SCR_EditableEntityComponent ed = SCR_EditableEntityComponent.Cast(e.FindComponent(SCR_EditableEntityComponent));
		if (ed && ed.GetInfo() && !ed.GetInfo().GetName().IsEmpty())
			return WidgetManager.Translate(ed.GetInfo().GetName());

		string prefab = ROOT_RCW_Ref.Prefab(e);
		if (!prefab.IsEmpty())
		{
			int slash = prefab.LastIndexOf("/");
			string n = prefab.Substring(slash + 1, prefab.Length() - slash - 1);
			n.Replace(".et", "");
			return n;
		}

		return fallback;
	}

	//------------------------------------------------------------------------------------------------
	//! Building with doors. startState: ROOT_RCW_EDoorState, -1 = setting.
	static ROOT_RCW_Device AddDoors(IEntity building, string name = "", int startState = -1)
	{
		if (!building || ROOT_RCW_Doors.Count(building) == 0)
			return null;

		ROOT_RCW_Device d = AddBase(ROOT_RCW_EType.DOOR, building, name, "Building");
		if (!d)
			return null;

		if (startState < 0)
			startState = ROOT_RCW_SettingsManager.Get().m_iDoorStartState;

		if (startState > 0)
		{
			array<int> changed = {};
			ROOT_RCW_Doors.SetState(d, 0, startState, false, changed);
		}

		return d;
	}

	//------------------------------------------------------------------------------------------------
	static ROOT_RCW_Device AddLight(IEntity light, string name = "")
	{
		if (!ROOT_RCW_Lights.IsLight(light))
			return null;

		ROOT_RCW_Device d = AddBase(ROOT_RCW_EType.LIGHT, light, name, "Light");
		if (d)
			d.m_bOn = ROOT_RCW_Lights.IsOn(light);

		return d;
	}

	//------------------------------------------------------------------------------------------------
	//! Vehicle (drone false) or drone (drone true; changedrone / disabledrone).
	static ROOT_RCW_Device AddVehicle(IEntity vehicle, bool drone = false, string name = "")
	{
		if (!vehicle)
			return null;

		int type = ROOT_RCW_EType.VEHICLE;
		if (drone)
			type = ROOT_RCW_EType.DRONE;

		return AddBase(type, vehicle, name, "Vehicle");
	}

	//------------------------------------------------------------------------------------------------
	//! Downloadable file. host may be null. seconds: download time without virtual size. execCustom: custom
	//! device id activated after the download, -1 = none.
	static ROOT_RCW_Device AddDatabase(IEntity host, string fileName, string content, int seconds = 5, string virtualSize = "", int encryption = 0, string key = "", int execCustom = -1)
	{
		ROOT_RCW_Device d = AddBase(ROOT_RCW_EType.DATABASE, null, fileName, "Database");
		if (!d)
			return null;

		d.m_Entity = host;
		if (host)
			d.m_vPos = host.GetOrigin();

		d.m_sFileName = fileName;
		d.m_sContent = content;
		d.m_iFileSize = Math.Max(seconds, 1);
		d.m_sVirtualSize = virtualSize;
		d.m_iEncryption = encryption;
		d.m_sEncryptionKey = key;
		d.m_iExecCustom = execCustom;
		if (encryption > 0 && key.IsEmpty())
			d.m_sEncryptionKey = ROOT_AER_Encryption.DefaultKey(encryption);

		return d;
	}

	//------------------------------------------------------------------------------------------------
	//! Custom device on any object. Effects: ROOT_RCW_ECustomEffect; scripts use GetOnCustomDevice().
	static ROOT_RCW_Device AddCustomDevice(IEntity e, string name, int onEffect = 0, int offEffect = 0, ResourceName prefab = "")
	{
		ROOT_RCW_Device d = AddBase(ROOT_RCW_EType.CUSTOM, e, name, "Custom device");
		if (!d)
			return null;

		d.m_iOnEffect = onEffect;
		d.m_iOffEffect = offEffect;
		d.m_sEffectPrefab = prefab;
		return d;
	}

	//------------------------------------------------------------------------------------------------
	static ROOT_RCW_Device AddGpsTracker(IEntity target, string name = "", float trackTime = 60, float frequency = 5, float lastPing = 30, string marker = "", bool retrack = true, bool hidden = false)
	{
		if (!target)
			return null;

		ROOT_RCW_Device d = AddBase(ROOT_RCW_EType.GPS, target, name, "GPS Tracker");
		if (!d)
			return null;

		d.m_fTrackTime = Math.Max(trackTime, 1);
		d.m_fTrackFrequency = Math.Max(frequency, 1);
		d.m_fLastPing = Math.Max(lastPing, 0);
		d.m_sMarker = marker;
		d.m_bRetrack = retrack;
		d.m_bHidden = hidden;
		return d;
	}

	//------------------------------------------------------------------------------------------------
	//! Power grid on a generator. radius: effect circle; SetGridArea sets an area instead.
	static ROOT_RCW_Device AddPowerGrid(IEntity generator, string name = "", float radius = 100, bool overload = true, ResourceName explosion = "", array<string> excludedPrefabs = null)
	{
		if (!generator)
			return null;

		ROOT_RCW_Device d = AddBase(ROOT_RCW_EType.POWERGRID, generator, name, "Power Grid");
		if (!d)
			return null;

		d.m_fRadius = Math.Max(radius, 1);
		d.m_bOverload = overload;
		d.m_sExplosion = explosion;
		if (excludedPrefabs)
			d.m_aExcludedPrefabs.Copy(excludedPrefabs);

		return d;
	}

	//------------------------------------------------------------------------------------------------
	//! Effect area of a power grid: half sizes a / b (m), angle (deg), ellipse or rectangle. a 0 = radius.
	static void SetGridArea(ROOT_RCW_Device d, vector center, float a, float b, float angle, bool rect)
	{
		if (!d)
			return;

		d.m_vAreaCenter = center;
		d.m_fAreaA = a;
		d.m_fAreaB = b;
		d.m_fAreaAngle = angle;
		d.m_bAreaRect = rect;
	}

	// Access -----------------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	//! Gives laptops access (replace: drop the old links first).
	static bool LinkDevice(ROOT_RCW_Device d, notnull array<IEntity> laptops, bool replace = false)
	{
		if (!Replication.IsServer() || !d)
			return false;

		array<string> keys = {};
		foreach (IEntity l : laptops)
		{
			string k = LaptopKey(l);
			if (!k.IsEmpty())
				keys.Insert(k);
		}

		ROOT_RCW_Registry.Get().Link(d, keys, replace);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Public device. futureOnly: laptops registered now get no access unless linked.
	static void SetPublic(ROOT_RCW_Device d, bool isPublic, bool futureOnly = false)
	{
		if (Replication.IsServer() && d)
			ROOT_RCW_Registry.Get().SetPublic(d, isPublic, futureOnly);
	}

	//------------------------------------------------------------------------------------------------
	//! Sets the identifier code (empty = random). grants: entering it gives access. False when taken.
	static bool SetDeviceIdentifier(ROOT_RCW_Device d, string code, bool grants = true)
	{
		return Replication.IsServer() && d && ROOT_RCW_Registry.Get().SetCode(d, code, grants);
	}

	//------------------------------------------------------------------------------------------------
	static void RevokeIdentifier(ROOT_RCW_Device d)
	{
		if (Replication.IsServer() && d)
			ROOT_RCW_Registry.Get().RevokeCode(d);
	}

	//------------------------------------------------------------------------------------------------
	static ROOT_RCW_Device Find(int type, int id)
	{
		return ROOT_RCW_Registry.Get().Find(type, id);
	}

	//------------------------------------------------------------------------------------------------
	static ROOT_RCW_Device FindByEntity(IEntity e, int type = 0)
	{
		return ROOT_RCW_Registry.Get().FindByEntity(type, e);
	}

	//------------------------------------------------------------------------------------------------
	static void Remove(ROOT_RCW_Device d)
	{
		if (Replication.IsServer())
			ROOT_RCW_Registry.Get().Remove(d);
	}

	// Effects ----------------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	//! door 0 = all. state ROOT_RCW_EDoorState. Returns the number of doors changed.
	static int SetDoorState(IEntity building, int door, int state)
	{
		ROOT_RCW_Device d = ROOT_RCW_Registry.Get().FindByEntity(ROOT_RCW_EType.DOOR, building);
		if (!Replication.IsServer() || !d)
			return 0;

		array<int> changed = {};
		ROOT_RCW_Doors.SetState(d, door, state, false, changed);
		return changed.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! Door n (1-based): open and locked.
	static bool GetDoorState(IEntity building, int door, out bool open, out bool locked)
	{
		array<BaseDoorComponent> doors = {};
		array<IEntity> owners = {};
		ROOT_RCW_Doors.Find(building, doors, owners);
		if (door < 1 || door > doors.Count())
			return false;

		open = ROOT_RCW_Doors.IsOpen(doors[door - 1]);
		locked = ROOT_RCW_Doors.IsLocked(owners[door - 1]);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static void SetLight(IEntity light, bool on)
	{
		if (Replication.IsServer())
			ROOT_RCW_Lights.Set(light, on);
	}

	//------------------------------------------------------------------------------------------------
	static void TriggerCustom(ROOT_RCW_Device d, bool activate)
	{
		if (Replication.IsServer() && d)
			ROOT_RCW_Custom.Trigger(d, activate, 0);
	}

	//------------------------------------------------------------------------------------------------
	static string PowerGrid(ROOT_RCW_Device d, string action)
	{
		if (!Replication.IsServer() || !d)
			return "";

		return ROOT_RCW_PowerGrid.Apply(d, action);
	}

	//------------------------------------------------------------------------------------------------
	static bool SetNumber(string key, float value)
	{
		return Replication.IsServer() && ROOT_RCW_SettingsManager.Get().SetNumber(key, value);
	}
}
