//! Server: device rows for listings (terminal and desktop).
class ROOT_RCW_Listing
{
	//------------------------------------------------------------------------------------------------
	static string Status(ROOT_RCW_Device d)
	{
		if (!d.m_Entity && d.m_iType != ROOT_RCW_EType.DATABASE && d.m_iType != ROOT_RCW_EType.GPS)
			return "Offline";

		switch (d.m_iType)
		{
			case ROOT_RCW_EType.DOOR: return ROOT_RCW_Doors.Status(d);
			case ROOT_RCW_EType.LIGHT:
			{
				if (ROOT_RCW_Lights.IsOn(d.m_Entity))
					return "On";

				return "Off";
			}

			case ROOT_RCW_EType.DRONE:
			{
				if (!d.IsAlive())
					return "Destroyed";

				return "Faction " + ROOT_RCW_Vehicles.GetFactionKey(d.m_Entity);
			}

			case ROOT_RCW_EType.DATABASE:
			{
				int bytes = ROOT_RCW_Database.ParseSize(d.m_sVirtualSize);
				if (bytes <= 0)
					bytes = d.m_sContent.Length();

				string enc;
				if (d.m_iEncryption > 0)
					enc = ", encrypted";

				return ROOT_RCW_Database.FileName(d) + ", " + ROOT_AER_Util.FormatSize(bytes) + enc;
			}

			case ROOT_RCW_EType.CUSTOM:
			{
				if (d.m_bActive)
					return "Active";

				return "Inactive";
			}

			case ROOT_RCW_EType.GPS: return d.m_sStatus;
			case ROOT_RCW_EType.VEHICLE:
			{
				if (!d.IsAlive())
					return "Destroyed";

				string engine = "engine off";
				if (ROOT_RCW_Vehicles.EngineOn(d.m_Entity))
					engine = "engine on";

				return string.Format("Fuel %1%2, %3", Math.Round(ROOT_RCW_Vehicles.GetFuel(d.m_Entity)), "%", engine);
			}

			case ROOT_RCW_EType.POWERGRID: return ROOT_RCW_PowerGrid.StateName(d);
		}

		return "";
	}

	//------------------------------------------------------------------------------------------------
	static string Location(ROOT_RCW_Device d)
	{
		if (!d.m_bAllowLocation || d.m_bHidden)
			return "-";

		return d.Grid();
	}

	//------------------------------------------------------------------------------------------------
	//! Desktop row fields: id, name, status, grid, code, type.
	static void Row(ROOT_RCW_Device d, notnull array<string> fields)
	{
		fields.Insert(d.m_iId.ToString());
		fields.Insert(d.m_sName);
		fields.Insert(Status(d));
		fields.Insert(Location(d));
		fields.Insert(d.m_sCode);
		fields.Insert(d.m_iType.ToString());
	}

	//------------------------------------------------------------------------------------------------
	//! Terminal lines of a category.
	static void Lines(notnull array<ROOT_RCW_Device> list, int type, notnull array<string> lines)
	{
		lines.Insert("== " + ROOT_RCW_Type.Label(type) + " ==");
		int n;
		foreach (ROOT_RCW_Device d : list)
		{
			if (d.m_iType != type)
				continue;

			n++;
			lines.Insert(string.Format("  #%1  %2  [%3]  grid %4", d.m_iId, ROOT_AER_Util.PadRight(d.m_sName, 22), Status(d), Location(d)));
		}

		if (n == 0)
			lines.Insert("  none");
	}

	//------------------------------------------------------------------------------------------------
	//! Detail lines of one device.
	static void Details(ROOT_RCW_Device d, notnull array<string> lines)
	{
		lines.Insert(string.Format("%1 #%2: %3", ROOT_RCW_Type.Label(d.m_iType), d.m_iId, d.m_sName));
		lines.Insert("  Status:   " + Status(d));
		lines.Insert("  Grid:     " + Location(d));
		switch (d.m_iType)
		{
			case ROOT_RCW_EType.DOOR:
			{
				array<BaseDoorComponent> doors = {};
				array<IEntity> owners = {};
				ROOT_RCW_Doors.Find(d.m_Entity, doors, owners);
				foreach (int i, BaseDoorComponent c : doors)
				{
					string s = "closed";
					if (ROOT_RCW_Doors.IsOpen(c))
						s = "open";

					if (ROOT_RCW_Doors.IsLocked(owners[i]))
						s += ", locked";

					lines.Insert(string.Format("  Door %1: %2", i + 1, s));
				}

				break;
			}

			case ROOT_RCW_EType.VEHICLE:
			case ROOT_RCW_EType.DRONE:
			{
				array<string> allowed = {};
				if (d.m_bFuel) allowed.Insert(string.Format("battery %1-%2", d.m_fFuelMin, d.m_fFuelMax));
				if (d.m_bSpeed) allowed.Insert(string.Format("speed %1 to %2", d.m_fSpeedMin, d.m_fSpeedMax));
				if (d.m_bBrakes) allowed.Insert(string.Format("brakes %1-%2", d.m_fBrakesMin, d.m_fBrakesMax));
				if (d.m_bLights) allowed.Insert("lights");
				if (d.m_bEngine) allowed.Insert("engine");
				if (d.m_bAlarm) allowed.Insert(string.Format("alarm %1-%2 s", d.m_fAlarmMin, d.m_fAlarmMax));
				lines.Insert("  Actions:  " + ROOT_AER_Util.JoinFrom(allowed, 0, ", "));
				break;
			}

			case ROOT_RCW_EType.GPS:
			{
				lines.Insert(string.Format("  Tracking: %1 s, every %2 s, retrack %3", d.m_fTrackTime, d.m_fTrackFrequency, ROOT_AER_Util.BoolStr(d.m_bRetrack)));
				break;
			}

			case ROOT_RCW_EType.POWERGRID:
			{
				lines.Insert(string.Format("  Lights:   %1, overload %2", ROOT_RCW_PowerGrid.Lights(d).Count(), ROOT_AER_Util.BoolStr(d.m_bOverload)));
				break;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Powered computers and routers on the subnet of c: "hostname  ip  type".
	static void Netscan(ROOT_AER_ComputerComponent c, notnull array<string> lines)
	{
		if (!c)
		{
			lines.Insert("Error: computer gone.");
			return;
		}

		ROOT_AER_NetworkComponent self = c.GetNetwork();
		if (!self || self.GetAddress().IsEmpty())
		{
			lines.Insert("Error: not connected to a network.");
			return;
		}

		string subnet = ROOT_AER_Util.Subnet(self.GetAddress());
		lines.Insert("Network " + subnet + ".0/24");
		if (!c)
			return;

		foreach (ROOT_AER_DeviceComponent dev : ROOT_AER_Manager.Get().GetDevices())
		{
			if (!dev || !dev.GetOwner())
				continue;

			ROOT_AER_NetworkComponent n = ROOT_AER_NetworkComponent.Of(dev.GetOwner());
			if (!n || n.GetAddress().IsEmpty() || ROOT_AER_Util.Subnet(n.GetAddress()) != subnet || !n.IsPowered())
				continue;

			string kind = "computer";
			if (n.IsRouter())
				kind = "router " + n.GetSsid();

			string name = dev.GetDeviceName();
			ROOT_AER_ComputerComponent cc = ROOT_AER_ComputerComponent.Of(dev.GetOwner());
			if (cc)
				name = cc.GetHostname();

			lines.Insert(string.Format("  %1  %2  %3", ROOT_AER_Util.PadRight(n.GetAddress(), 16), ROOT_AER_Util.PadRight(name, 20), kind));
		}
	}
}
