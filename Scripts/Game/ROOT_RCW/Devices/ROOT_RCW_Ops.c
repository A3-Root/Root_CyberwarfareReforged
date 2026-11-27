//! Server: one prepared device operation. Built and validated by ROOT_RCW_Ops, confirmed by the caller, then Run.
class ROOT_RCW_Op : Managed
{
	ROOT_AER_ComputerComponent m_Payer;
	float m_fCost;					//!< Wh
	string m_sSummary;				//!< What it does, for the confirmation
	int m_iPlayerId;				//!< Operator
	ref array<ROOT_RCW_Device> m_aDevices = {};
	bool m_bHasPayer;				//!< A payer computer was set when the operation was built

	//------------------------------------------------------------------------------------------------
	//! Device type needs its object to run.
	protected static bool NeedsEntity(ROOT_RCW_Device d)
	{
		switch (d.m_iType)
		{
			case ROOT_RCW_EType.DOOR:
			case ROOT_RCW_EType.LIGHT:
			case ROOT_RCW_EType.DRONE:
			case ROOT_RCW_EType.VEHICLE:
			case ROOT_RCW_EType.GPS:
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Drops devices removed or destroyed since the operation was built (confirmation may come late).
	//! Returns an error text when nothing is left or the paying computer is gone.
	protected string Revalidate()
	{
		if (m_bHasPayer && !m_Payer)
			return "Error: the paying computer is gone.";

		ROOT_RCW_Registry r = ROOT_RCW_Registry.Get();
		for (int i = m_aDevices.Count() - 1; i >= 0; i--)
		{
			ROOT_RCW_Device d = m_aDevices[i];
			if (!d || r.FindKey(d.Key()) != d || (NeedsEntity(d) && !d.IsAlive()))
				m_aDevices.Remove(i);
		}

		if (m_aDevices.IsEmpty())
			return "Error: the device no longer exists.";

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Runs the operation and returns the result lines.
	string Run()
	{
		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Checks the battery, runs, then consumes power. Returns the output text.
	string Execute()
	{
		string invalid = Revalidate();
		if (!invalid.IsEmpty())
			return invalid;

		if (!ROOT_RCW_Power.Has(m_Payer, m_fCost))
			return string.Format("Error: insufficient power. Need %1 Wh, have %2.", ROOT_RCW_Util.Fmt(m_fCost), ROOT_RCW_Power.Battery(m_Payer));

		string res = Run();
		if (!res.StartsWith("Error"))
			ROOT_RCW_Power.Consume(m_Payer, m_fCost);

		return res;
	}

	//------------------------------------------------------------------------------------------------
	string Question()
	{
		return string.Format("%1 Cost: %2 Wh, battery: %3. Continue? (y/n)", m_sSummary, ROOT_RCW_Util.Fmt(m_fCost), ROOT_RCW_Power.Battery(m_Payer));
	}
}

class ROOT_RCW_DoorOp : ROOT_RCW_Op
{
	int m_iDoor;
	int m_iState;

	override string Run()
	{
		ROOT_RCW_Device d = m_aDevices[0];
		array<int> changed = {};
		ROOT_RCW_Doors.SetState(d, m_iDoor, m_iState, false, changed);
		return string.Format("Building #%1: %2 door(s) set to %3.", d.m_iId, changed.Count(), ROOT_RCW_Type.DoorStateName(m_iState));
	}
}

class ROOT_RCW_LightOp : ROOT_RCW_Op
{
	bool m_bOn;

	override string Run()
	{
		foreach (ROOT_RCW_Device d : m_aDevices)
		{
			ROOT_RCW_Lights.Set(d.m_Entity, m_bOn);
			d.m_bOn = m_bOn;
		}

		string state = "off";
		if (m_bOn)
			state = "on";

		return string.Format("%1 light(s) turned %2.", m_aDevices.Count(), state);
	}
}

class ROOT_RCW_DroneOp : ROOT_RCW_Op
{
	bool m_bDisable;
	string m_sSide;

	override string Run()
	{
		int n;
		string err;
		foreach (ROOT_RCW_Device d : m_aDevices)
		{
			string e;
			if (m_bDisable)
				e = ROOT_RCW_Vehicles.Destroy(d.m_Entity);
			else
				e = ROOT_RCW_Vehicles.SetFaction(d.m_Entity, m_sSide);

			if (e.IsEmpty())
				n++;
			else
				err = e;
		}

		if (n == 0 && !err.IsEmpty())
			return err;

		if (m_bDisable)
			return string.Format("%1 drone(s) disabled.", n);

		return string.Format("%1 drone(s) moved to %2.", n, m_sSide);
	}
}

class ROOT_RCW_VehicleOp : ROOT_RCW_Op
{
	string m_sAction;
	float m_fValue;
	bool m_bOn;

	override string Run()
	{
		ROOT_RCW_Device d = m_aDevices[0];
		IEntity e = d.m_Entity;
		string err;
		switch (m_sAction)
		{
			case "battery":
			case "fuel": err = ROOT_RCW_Vehicles.SetFuel(e, m_fValue); break;
			case "speed": err = ROOT_RCW_Vehicles.AddSpeed(e, m_fValue); break;
			case "brakes": err = ROOT_RCW_Vehicles.Brake(e, m_fValue); break;
			case "lights":
			{
				ROOT_RCW_Lights.Set(e, m_bOn);
				d.m_iLightsToggles++;
				d.m_fLightsLast = ROOT_RCW_Registry.Now();
				break;
			}

			case "engine":
			{
				err = ROOT_RCW_Vehicles.Engine(e, m_bOn);
				d.m_iEngineToggles++;
				d.m_fEngineLast = ROOT_RCW_Registry.Now();
				break;
			}

			case "alarm": err = ROOT_RCW_Vehicles.Alarm(e, m_fValue); break;
		}

		if (!err.IsEmpty())
			return err;

		return string.Format("Vehicle #%1 (%2): %3 %4 done.", d.m_iId, d.m_sName, m_sAction, ROOT_RCW_Util.Fmt(m_fValue));
	}
}

class ROOT_RCW_CustomOp : ROOT_RCW_Op
{
	bool m_bActivate;

	override string Run()
	{
		ROOT_RCW_Device d = m_aDevices[0];
		ROOT_RCW_Custom.Trigger(d, m_bActivate, m_iPlayerId);
		if (m_bActivate)
			return string.Format("Custom device #%1 (%2) activated.", d.m_iId, d.m_sName);

		return string.Format("Custom device #%1 (%2) deactivated.", d.m_iId, d.m_sName);
	}
}

class ROOT_RCW_GridOp : ROOT_RCW_Op
{
	string m_sAction;
	ref array<IEntity> m_aLights;	//!< Lights found when the operation was built

	override string Run()
	{
		return ROOT_RCW_PowerGrid.Apply(m_aDevices[0], m_sAction, m_aLights);
	}
}

class ROOT_RCW_GpsOp : ROOT_RCW_Op
{
	override string Run()
	{
		return ROOT_RCW_Gps.Start(m_aDevices[0], m_iPlayerId);
	}
}

//! Server: builds operations from command arguments. Every builder returns null with the error in reason.
class ROOT_RCW_Ops
{
	//------------------------------------------------------------------------------------------------
	protected static void Base(ROOT_RCW_Op op, ROOT_AER_ComputerComponent caller, notnull array<ROOT_AER_ComputerComponent> computers, int playerId, ROOT_RCW_Device d, float cost)
	{
		op.m_iPlayerId = playerId;
		op.m_fCost = cost;
		op.m_Payer = ROOT_RCW_Power.Payer(caller, computers, d);
		op.m_bHasPayer = op.m_Payer != null;
		if (d)
			op.m_aDevices.Insert(d);
	}

	//------------------------------------------------------------------------------------------------
	//! Device list for an id, code, or "a" (all accessible of the type).
	static bool Targets(notnull array<ROOT_AER_ComputerComponent> computers, int type, string arg, notnull array<ROOT_RCW_Device> result, out string reason)
	{
		if (ROOT_AER_Util.Lower(arg) == "a" || ROOT_AER_Util.Lower(arg) == "all")
		{
			ROOT_RCW_Access.Accessible(computers, type, result);
			if (result.IsEmpty())
			{
				reason = "Error: no accessible " + ROOT_RCW_Type.Label(type) + ".";
				return false;
			}

			return true;
		}

		ROOT_RCW_Device d = ROOT_RCW_Access.Resolve(computers, type, arg, reason);
		if (!d)
			return false;

		result.Insert(d);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static ROOT_RCW_Op Door(ROOT_AER_ComputerComponent caller, notnull array<ROOT_AER_ComputerComponent> computers, int playerId, string building, string door, string state, out string reason)
	{
		ROOT_RCW_Device d = ROOT_RCW_Access.Resolve(computers, ROOT_RCW_EType.DOOR, building, reason);
		if (!d)
			return null;

		if (!d.IsAlive())
		{
			reason = "Error: building no longer exists.";
			return null;
		}

		int s = ROOT_RCW_Type.DoorStateFrom(state);
		if (s < 0)
		{
			reason = "Error: state must be open, close, lock, unlock, lockopen or lockclosed.";
			return null;
		}

		int n = 0;
		if (ROOT_AER_Util.Lower(door) != "a")
		{
			n = ROOT_RCW_Util.Int(door);
			if (n < 1 || n > ROOT_RCW_Doors.Count(d.m_Entity))
			{
				reason = string.Format("Error: door %1 not found in building #%2 (1-%3).", door, d.m_iId, ROOT_RCW_Doors.Count(d.m_Entity));
				return null;
			}
		}

		array<int> changed = {};
		ROOT_RCW_Doors.SetState(d, n, s, true, changed);
		if (changed.IsEmpty())
		{
			reason = "Door(s) already in that state.";
			return null;
		}

		ROOT_RCW_DoorOp op = new ROOT_RCW_DoorOp();
		Base(op, caller, computers, playerId, d, ROOT_RCW_Power.Cost(d, ROOT_RCW_SettingsManager.Get().m_fDoorCost) * changed.Count());
		op.m_iDoor = n;
		op.m_iState = s;
		op.m_sSummary = string.Format("Set %1 door(s) of building #%2 to %3.", changed.Count(), d.m_iId, ROOT_RCW_Type.DoorStateName(s));
		return op;
	}

	//------------------------------------------------------------------------------------------------
	static ROOT_RCW_Op Light(ROOT_AER_ComputerComponent caller, notnull array<ROOT_AER_ComputerComponent> computers, int playerId, string target, string state, out string reason)
	{
		string st = ROOT_AER_Util.Lower(state);
		if (st != "on" && st != "off")
		{
			reason = "Error: state must be 'on' or 'off'.";
			return null;
		}

		array<ROOT_RCW_Device> list = {};
		if (!Targets(computers, ROOT_RCW_EType.LIGHT, target, list, reason))
			return null;

		ROOT_RCW_LightOp op = new ROOT_RCW_LightOp();
		Base(op, caller, computers, playerId, list[0], 0);
		op.m_aDevices.Copy(list);
		op.m_bOn = st == "on";
		foreach (ROOT_RCW_Device d : list)
		{
			op.m_fCost += ROOT_RCW_Power.Cost(d, ROOT_RCW_SettingsManager.Get().m_fLightCost);
		}

		op.m_sSummary = string.Format("Turn %1 light(s) %2.", list.Count(), st);
		return op;
	}

	//------------------------------------------------------------------------------------------------
	static ROOT_RCW_Op Drone(ROOT_AER_ComputerComponent caller, notnull array<ROOT_AER_ComputerComponent> computers, int playerId, string target, bool disable, string side, out string reason)
	{
		array<ROOT_RCW_Device> list = {};
		if (!Targets(computers, ROOT_RCW_EType.DRONE, target, list, reason))
			return null;

		ROOT_RCW_DroneOp op = new ROOT_RCW_DroneOp();
		Base(op, caller, computers, playerId, list[0], 0);
		op.m_bDisable = disable;
		op.m_sSide = side;
		string key = ROOT_RCW_Vehicles.FactionKey(side);
		ROOT_RCW_Settings s = ROOT_RCW_SettingsManager.Get();
		foreach (ROOT_RCW_Device d : list)
		{
			if (!d.IsAlive())
				continue;

			if (!disable && ROOT_RCW_Vehicles.GetFactionKey(d.m_Entity) == key)
				continue;

			op.m_aDevices.Insert(d);
			if (disable)
				op.m_fCost += ROOT_RCW_Power.Cost(d, s.m_fDroneHackCost);
			else
				op.m_fCost += ROOT_RCW_Power.Cost(d, s.m_fDroneSideCost);
		}

		op.m_aDevices.RemoveOrdered(0);
		if (op.m_aDevices.IsEmpty())
		{
			reason = "Error: no drone needs this change.";
			return null;
		}

		if (disable)
			op.m_sSummary = string.Format("DESTROY %1 drone(s). This is permanent.", op.m_aDevices.Count());
		else
			op.m_sSummary = string.Format("Move %1 drone(s) to %2.", op.m_aDevices.Count(), side);

		return op;
	}

	//------------------------------------------------------------------------------------------------
	static ROOT_RCW_Op Vehicle(ROOT_AER_ComputerComponent caller, notnull array<ROOT_AER_ComputerComponent> computers, int playerId, string target, string action, string value, out string reason)
	{
		ROOT_RCW_Device d = ROOT_RCW_Access.Resolve(computers, ROOT_RCW_EType.VEHICLE, target, reason);
		if (!d)
			return null;

		if (!d.IsAlive())
		{
			reason = "Error: vehicle destroyed or gone.";
			return null;
		}

		string a = ROOT_AER_Util.Lower(action);
		string v = ROOT_AER_Util.Lower(value);
		float num = value.ToFloat();
		bool on = v == "on";
		float now = ROOT_RCW_Registry.Now();
		switch (a)
		{
			case "battery":
			case "fuel":
			{
				if (!d.m_bFuel) { reason = "Error: fuel control disabled on this vehicle."; return null; }
				if (!ROOT_RCW_Util.IsNumber(value)) { reason = "Error: value must be a number."; return null; }
				if (num <= 100 && (num < d.m_fFuelMin || num > d.m_fFuelMax)) { reason = string.Format("Error: fuel must be %1-%2.", d.m_fFuelMin, d.m_fFuelMax); return null; }
				break;
			}

			case "speed":
			{
				if (!d.m_bSpeed) { reason = "Error: speed control disabled on this vehicle."; return null; }
				if (!ROOT_RCW_Util.IsNumber(value) || num < d.m_fSpeedMin || num > d.m_fSpeedMax) { reason = string.Format("Error: speed must be %1 to %2 km/h.", d.m_fSpeedMin, d.m_fSpeedMax); return null; }
				break;
			}

			case "brakes":
			{
				if (!d.m_bBrakes) { reason = "Error: brake control disabled on this vehicle."; return null; }
				if (!ROOT_RCW_Util.IsNumber(value))
					num = d.m_fBrakesMax;

				num = Math.Clamp(num, d.m_fBrakesMin, d.m_fBrakesMax);
				break;
			}

			case "lights":
			{
				if (!d.m_bLights) { reason = "Error: light control disabled on this vehicle."; return null; }
				if (v != "on" && v != "off") { reason = "Error: value must be on or off."; return null; }
				if (d.m_iLightsMax > 0 && d.m_iLightsToggles >= d.m_iLightsMax) { reason = "Error: light toggle limit reached."; return null; }
				if (now - d.m_fLightsLast < d.m_fLightsCooldown) { reason = string.Format("Error: lights cooling down, %1 s left.", Math.Ceil(d.m_fLightsCooldown - now + d.m_fLightsLast)); return null; }
				break;
			}

			case "engine":
			{
				if (!d.m_bEngine) { reason = "Error: engine control disabled on this vehicle."; return null; }
				if (v != "on" && v != "off") { reason = "Error: value must be on or off."; return null; }
				if (d.m_iEngineMax > 0 && d.m_iEngineToggles >= d.m_iEngineMax) { reason = "Error: engine toggle limit reached."; return null; }
				if (now - d.m_fEngineLast < d.m_fEngineCooldown) { reason = string.Format("Error: engine cooling down, %1 s left.", Math.Ceil(d.m_fEngineCooldown - now + d.m_fEngineLast)); return null; }
				break;
			}

			case "alarm":
			{
				if (!d.m_bAlarm) { reason = "Error: alarm control disabled on this vehicle."; return null; }
				if (!ROOT_RCW_Util.IsNumber(value) || num < d.m_fAlarmMin || num > d.m_fAlarmMax) { reason = string.Format("Error: alarm must be %1-%2 s.", d.m_fAlarmMin, d.m_fAlarmMax); return null; }
				break;
			}

			default:
			{
				reason = "Error: action must be battery, speed, brakes, lights, engine or alarm.";
				return null;
			}
		}

		ROOT_RCW_VehicleOp op = new ROOT_RCW_VehicleOp();
		Base(op, caller, computers, playerId, d, ROOT_RCW_Power.Cost(d, ROOT_RCW_SettingsManager.Get().m_fVehicleCost));
		op.m_sAction = a;
		op.m_fValue = num;
		op.m_bOn = on;
		op.m_sSummary = string.Format("Vehicle #%1 (%2): %3 %4.", d.m_iId, d.m_sName, a, value);
		return op;
	}

	//------------------------------------------------------------------------------------------------
	static ROOT_RCW_Op Custom(ROOT_AER_ComputerComponent caller, notnull array<ROOT_AER_ComputerComponent> computers, int playerId, string target, string state, out string reason)
	{
		ROOT_RCW_Device d = ROOT_RCW_Access.Resolve(computers, ROOT_RCW_EType.CUSTOM, target, reason);
		if (!d)
			return null;

		string s = ROOT_AER_Util.Lower(state);
		if (s != "activate" && s != "deactivate")
		{
			reason = "Error: state must be 'activate' or 'deactivate'.";
			return null;
		}

		ROOT_RCW_CustomOp op = new ROOT_RCW_CustomOp();
		Base(op, caller, computers, playerId, d, ROOT_RCW_Power.Cost(d, ROOT_RCW_SettingsManager.Get().m_fCustomCost));
		op.m_bActivate = s == "activate";
		op.m_sSummary = string.Format("%1 custom device #%2 (%3).", state, d.m_iId, d.m_sName);
		return op;
	}

	//------------------------------------------------------------------------------------------------
	static ROOT_RCW_Op Grid(ROOT_AER_ComputerComponent caller, notnull array<ROOT_AER_ComputerComponent> computers, int playerId, string target, string action, out string reason)
	{
		ROOT_RCW_Device d = ROOT_RCW_Access.Resolve(computers, ROOT_RCW_EType.POWERGRID, target, reason);
		if (!d)
			return null;

		string a = ROOT_AER_Util.Lower(action);
		if (a != "on" && a != "off" && a != "overload")
		{
			reason = "Error: action must be 'on', 'off' or 'overload'.";
			return null;
		}

		if (d.m_bDestroyed)
		{
			reason = "Error: power grid destroyed.";
			return null;
		}

		if (a == "overload" && !d.m_bOverload)
		{
			reason = "Error: this power grid cannot be overloaded.";
			return null;
		}

		ROOT_RCW_GridOp op = new ROOT_RCW_GridOp();
		Base(op, caller, computers, playerId, d, ROOT_RCW_Power.Cost(d, ROOT_RCW_SettingsManager.Get().m_fPowerGridCost));
		op.m_sAction = a;
		op.m_aLights = ROOT_RCW_PowerGrid.Lights(d);
		op.m_sSummary = string.Format("Power grid #%1 (%2): %3, %4 lights affected.", d.m_iId, d.m_sName, a, op.m_aLights.Count());
		if (a == "overload")
			op.m_sSummary += " OVERLOAD IS PERMANENT.";

		return op;
	}

	//------------------------------------------------------------------------------------------------
	static ROOT_RCW_Op Gps(ROOT_AER_ComputerComponent caller, notnull array<ROOT_AER_ComputerComponent> computers, int playerId, string target, out string reason)
	{
		ROOT_RCW_Device d = ROOT_RCW_Access.Resolve(computers, ROOT_RCW_EType.GPS, target, reason);
		if (!d)
			return null;

		if (!ROOT_RCW_Gps.CanStart(d, reason))
			return null;

		ROOT_RCW_GpsOp op = new ROOT_RCW_GpsOp();
		Base(op, caller, computers, playerId, d, ROOT_RCW_Power.Cost(d, ROOT_RCW_SettingsManager.Get().m_fGpsCost));
		op.m_sSummary = string.Format("Track GPS #%1 (%2) for %3 s.", d.m_iId, d.m_sName, d.m_fTrackTime);
		return op;
	}
}
