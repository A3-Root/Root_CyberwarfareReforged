//! Hackable device categories.
enum ROOT_RCW_EType
{
	NONE,
	DOOR,		//!< Building with doors
	LIGHT,
	DRONE,
	DATABASE,
	CUSTOM,
	GPS,
	VEHICLE,
	POWERGRID
}

//! Door states and start states.
enum ROOT_RCW_EDoorState
{
	UNCHANGED,
	OPEN,
	CLOSED,
	LOCKOPEN,
	LOCKCLOSED,
	UNLOCKED,
	LOCKED		//!< Lock only, door does not move
}

//! Custom device effects (activation / deactivation).
enum ROOT_RCW_ECustomEffect
{
	NONE,
	LIGHTS_ON,
	LIGHTS_OFF,
	DOORS_OPEN,
	DOORS_CLOSE,
	DOORS_LOCK,
	DOORS_UNLOCK,
	ENGINE_ON,
	ENGINE_OFF,
	POWER_ON,		//!< AER device power on
	POWER_OFF,
	EXPLODE,
	DELETE,
	SPAWN_PREFAB	//!< Spawns the effect prefab at the device
}

class ROOT_RCW_Type
{
	//------------------------------------------------------------------------------------------------
	//! Command line category name.
	static string Key(int type)
	{
		switch (type)
		{
			case ROOT_RCW_EType.DOOR: return "doors";
			case ROOT_RCW_EType.LIGHT: return "lights";
			case ROOT_RCW_EType.DRONE: return "drones";
			case ROOT_RCW_EType.DATABASE: return "files";
			case ROOT_RCW_EType.CUSTOM: return "custom";
			case ROOT_RCW_EType.GPS: return "gps";
			case ROOT_RCW_EType.VEHICLE: return "vehicles";
			case ROOT_RCW_EType.POWERGRID: return "powergrids";
		}

		return "";
	}

	//------------------------------------------------------------------------------------------------
	static string Label(int type)
	{
		switch (type)
		{
			case ROOT_RCW_EType.DOOR: return "Doors";
			case ROOT_RCW_EType.LIGHT: return "Lights";
			case ROOT_RCW_EType.DRONE: return "Drones";
			case ROOT_RCW_EType.DATABASE: return "Databases";
			case ROOT_RCW_EType.CUSTOM: return "Custom devices";
			case ROOT_RCW_EType.GPS: return "GPS trackers";
			case ROOT_RCW_EType.VEHICLE: return "Vehicles";
			case ROOT_RCW_EType.POWERGRID: return "Power grids";
		}

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Category from a command line name ("doors", "door", "a" = NONE with all set).
	static int FromKey(string key, out bool all)
	{
		all = false;
		string k = ROOT_AER_Util.Lower(key);
		if (k == "all" || k == "a")
		{
			all = true;
			return ROOT_RCW_EType.NONE;
		}

		for (int t = ROOT_RCW_EType.DOOR; t <= ROOT_RCW_EType.POWERGRID; t++)
		{
			string n = Key(t);
			if (k == n || k + "s" == n || k == n.Substring(0, n.Length() - 1))
				return t;
		}

		if (k == "file" || k == "database" || k == "databases")
			return ROOT_RCW_EType.DATABASE;

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	static string DoorStateName(int state)
	{
		switch (state)
		{
			case ROOT_RCW_EDoorState.OPEN: return "open";
			case ROOT_RCW_EDoorState.CLOSED: return "close";
			case ROOT_RCW_EDoorState.LOCKOPEN: return "lockopen";
			case ROOT_RCW_EDoorState.LOCKCLOSED: return "lockclosed";
			case ROOT_RCW_EDoorState.UNLOCKED: return "unlock";
			case ROOT_RCW_EDoorState.LOCKED: return "lock";
		}

		return "unchanged";
	}

	//------------------------------------------------------------------------------------------------
	static int DoorStateFrom(string name)
	{
		switch (ROOT_AER_Util.Lower(name))
		{
			case "open": return ROOT_RCW_EDoorState.OPEN;
			case "close":
			case "closed": return ROOT_RCW_EDoorState.CLOSED;
			case "lockopen": return ROOT_RCW_EDoorState.LOCKOPEN;
			case "lockclosed": return ROOT_RCW_EDoorState.LOCKCLOSED;
			case "unlock":
			case "unlocked": return ROOT_RCW_EDoorState.UNLOCKED;
			case "lock":
			case "locked": return ROOT_RCW_EDoorState.LOCKED;
		}

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	static void CustomEffects(notnull array<string> values, notnull array<string> labels)
	{
		array<string> l = {"None", "Lights on", "Lights off", "Open doors", "Close doors", "Lock doors", "Unlock doors", "Engine on", "Engine off", "AER power on", "AER power off", "Explosion", "Delete object", "Spawn prefab"};
		foreach (int i, string s : l)
		{
			values.Insert(i.ToString());
			labels.Insert(s);
		}
	}
}
