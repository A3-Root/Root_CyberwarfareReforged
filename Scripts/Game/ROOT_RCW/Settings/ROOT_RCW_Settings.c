//! Cyber Warfare settings. Source: RCW System module, else mission header (m_ROOT_RCW_Settings), else
//! Configs/ROOT_RCW/Settings.conf, else the defaults below. Read on the server; clients receive PackClient().
[BaseContainerProps(configRoot: true)]
class ROOT_RCW_Settings
{
	// Main
	[Attribute("/network/tools", desc: "Default hacking tools directory", category: "Main")]
	string m_sDefaultToolsPath;

	[Attribute("1", desc: "Game Master device link lists show every computer, not only registered hackable laptops", category: "Main")]
	bool m_bListAllLaptops;

	// Power costs (Wh)
	[Attribute("2", desc: "Power per door operation (Wh)", params: "0 1000 0.1", category: "Power")]
	float m_fDoorCost;

	[Attribute("1", desc: "Power per light operation (Wh)", params: "0 1000 0.1", category: "Power")]
	float m_fLightCost;

	[Attribute("20", desc: "Power to change a drone faction (Wh)", params: "0 1000 0.1", category: "Power")]
	float m_fDroneSideCost;

	[Attribute("10", desc: "Power to disable a drone (Wh)", params: "0 1000 0.1", category: "Power")]
	float m_fDroneHackCost;

	[Attribute("10", desc: "Power per custom device operation (Wh)", params: "0 1000 0.1", category: "Power")]
	float m_fCustomCost;

	[Attribute("2", desc: "Power per vehicle operation (Wh)", params: "0 1000 0.1", category: "Power")]
	float m_fVehicleCost;

	[Attribute("10", desc: "Power per GPS tracking run (Wh)", params: "0 1000 0.1", category: "Power")]
	float m_fGpsCost;

	[Attribute("15", desc: "Power per power grid operation (Wh)", params: "0 1000 0.1", category: "Power")]
	float m_fPowerGridCost;

	[Attribute("5", desc: "Power per Remote Access connection (Wh)", params: "0 1000 0.1", category: "Power")]
	float m_fHackSshCost;

	// Doors
	[Attribute("0", uiwidget: UIWidgets.ComboBox, desc: "Door state applied when doors are registered", enums: { ParamEnum("Unchanged", "0"), ParamEnum("Open", "1"), ParamEnum("Closed", "2"), ParamEnum("Locked open", "3"), ParamEnum("Locked closed", "4"), ParamEnum("Unlocked", "5") }, category: "Doors")]
	int m_iDoorStartState;

	// Identifiers
	[Attribute("1", desc: "Give every registered device an 8 character identifier code", category: "Identifiers")]
	bool m_bDeviceIdentifiers;

	[Attribute("1", desc: "Identifier codes only work on computers connected to a network", category: "Identifiers")]
	bool m_bIdentifierOnline;

	[Attribute("600", desc: "Seconds a granting code gives a computer access", params: "10 86400 1", category: "Identifiers")]
	float m_fIdentifierGrantSeconds;

	// GPS
	[Attribute("0.3", desc: "Chance to find a tracker when sweeping without a tracker in hand", params: "0 1 0.01", category: "GPS")]
	float m_fGpsSearchChanceNormal;

	[Attribute("0.8", desc: "Chance to find a tracker when sweeping with a tracker in hand", params: "0 1 0.01", category: "GPS")]
	float m_fGpsSearchChanceTool;

	[Attribute("1", desc: "Colour entry of an active track marker (index in the map marker colour list)", params: "0 20 1", category: "GPS")]
	int m_iGpsColorActive;

	[Attribute("3", desc: "Colour entry of the last ping marker (index in the map marker colour list)", params: "0 20 1", category: "GPS")]
	int m_iGpsColorLastPing;

	[Attribute("", desc: "Faction keys allowed to attach trackers, comma separated, empty = everyone", category: "GPS")]
	string m_sGpsAttachWhitelist;

	// Remote Access
	[Attribute("1", desc: "Remote Access (hackssh) enabled", category: "Remote Access")]
	bool m_bHackSshEnabled;

	[Attribute("600", desc: "Remote Access session closes after this many idle seconds, 0 = never", params: "0 86400 1", category: "Remote Access")]
	float m_fHackSshIdleTimeout;

	// Cleanup
	[Attribute("1", desc: "Remove devices whose object no longer exists", category: "Cleanup")]
	bool m_bCleanupEnabled;

	[Attribute("60", desc: "Seconds between cleanup passes", params: "5 3600 1", category: "Cleanup")]
	float m_fCleanupInterval;

	[Attribute("3", desc: "Missed passes before a device is removed", params: "1 100 1", category: "Cleanup")]
	int m_iCleanupStrikes;

	// Rubber Ducky
	[Attribute("1", desc: "Rubber Ducky drives create a login on the computer they are inserted into", category: "Rubber Ducky")]
	bool m_bRubberduckyCredentials;

	[Attribute("ducky", desc: "Rubber Ducky user name", category: "Rubber Ducky")]
	string m_sRubberduckyUser;

	[Attribute("quack", desc: "Rubber Ducky password", category: "Rubber Ducky")]
	string m_sRubberduckyPassword;

	// Intro
	[Attribute("1", desc: "Hackerman splash when the Hackerman app opens", category: "Intro")]
	bool m_bIntroEnabled;

	[Attribute("300", desc: "Seconds before the splash shows again", params: "0 86400 1", category: "Intro")]
	float m_fIntroCooldown;

	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Splash video (.bk2); empty = image splash", params: "bk2", category: "Intro")]
	ResourceName m_sIntroVideo;

	//------------------------------------------------------------------------------------------------
	//! Keys accepted by SetNumber (Game Master and API).
	static void NumberKeys(notnull array<string> keys)
	{
		array<string> k = {"door_cost", "light_cost", "drone_side_cost", "drone_hack_cost", "custom_cost", "vehicle_cost", "gps_cost", "powergrid_cost", "hackssh_cost", "door_start_state", "identifiers", "identifier_online", "grant_seconds", "gps_chance_normal", "gps_chance_tool", "hackssh_enabled", "hackssh_idle", "cleanup", "intro"};
		keys.Copy(k);
	}

	//------------------------------------------------------------------------------------------------
	float GetNumber(string key)
	{
		switch (key)
		{
			case "door_cost": return m_fDoorCost;
			case "light_cost": return m_fLightCost;
			case "drone_side_cost": return m_fDroneSideCost;
			case "drone_hack_cost": return m_fDroneHackCost;
			case "custom_cost": return m_fCustomCost;
			case "vehicle_cost": return m_fVehicleCost;
			case "gps_cost": return m_fGpsCost;
			case "powergrid_cost": return m_fPowerGridCost;
			case "hackssh_cost": return m_fHackSshCost;
			case "door_start_state": return m_iDoorStartState;
			case "identifiers": return ROOT_AER_Util.BoolNum(m_bDeviceIdentifiers);
			case "identifier_online": return ROOT_AER_Util.BoolNum(m_bIdentifierOnline);
			case "grant_seconds": return m_fIdentifierGrantSeconds;
			case "gps_chance_normal": return m_fGpsSearchChanceNormal;
			case "gps_chance_tool": return m_fGpsSearchChanceTool;
			case "hackssh_enabled": return ROOT_AER_Util.BoolNum(m_bHackSshEnabled);
			case "hackssh_idle": return m_fHackSshIdleTimeout;
			case "cleanup": return ROOT_AER_Util.BoolNum(m_bCleanupEnabled);
			case "intro": return ROOT_AER_Util.BoolNum(m_bIntroEnabled);
		}

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	bool SetNumber(string key, float v)
	{
		switch (key)
		{
			case "door_cost": m_fDoorCost = Math.Max(v, 0); return true;
			case "light_cost": m_fLightCost = Math.Max(v, 0); return true;
			case "drone_side_cost": m_fDroneSideCost = Math.Max(v, 0); return true;
			case "drone_hack_cost": m_fDroneHackCost = Math.Max(v, 0); return true;
			case "custom_cost": m_fCustomCost = Math.Max(v, 0); return true;
			case "vehicle_cost": m_fVehicleCost = Math.Max(v, 0); return true;
			case "gps_cost": m_fGpsCost = Math.Max(v, 0); return true;
			case "powergrid_cost": m_fPowerGridCost = Math.Max(v, 0); return true;
			case "hackssh_cost": m_fHackSshCost = Math.Max(v, 0); return true;
			case "door_start_state": m_iDoorStartState = Math.Clamp(v, 0, 5); return true;
			case "identifiers": m_bDeviceIdentifiers = v != 0; return true;
			case "identifier_online": m_bIdentifierOnline = v != 0; return true;
			case "grant_seconds": m_fIdentifierGrantSeconds = Math.Max(v, 10); return true;
			case "gps_chance_normal": m_fGpsSearchChanceNormal = Math.Clamp(v, 0, 1); return true;
			case "gps_chance_tool": m_fGpsSearchChanceTool = Math.Clamp(v, 0, 1); return true;
			case "hackssh_enabled": m_bHackSshEnabled = v != 0; return true;
			case "hackssh_idle": m_fHackSshIdleTimeout = Math.Max(v, 0); return true;
			case "cleanup": m_bCleanupEnabled = v != 0; return true;
			case "intro": m_bIntroEnabled = v != 0; return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Values clients need: intro splash.
	string PackClient()
	{
		array<string> f = {ROOT_AER_Util.BoolStr(m_bIntroEnabled), m_fIntroCooldown.ToString(), m_sIntroVideo, m_iGpsColorActive.ToString(), m_iGpsColorLastPing.ToString()};
		return ROOT_AER_Codec.Join(f);
	}

	//------------------------------------------------------------------------------------------------
	void UnpackClient(string packed)
	{
		array<string> f = ROOT_AER_Codec.Split(packed);
		if (f.Count() < 5)
			return;

		m_bIntroEnabled = f[0] == "1";
		m_fIntroCooldown = f[1].ToFloat();
		m_sIntroVideo = f[2];
		m_iGpsColorActive = f[3].ToInt();
		m_iGpsColorLastPing = f[4].ToInt();
	}
}
