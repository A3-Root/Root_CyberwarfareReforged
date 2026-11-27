//! Small helpers.
class ROOT_RCW_Util
{
	//------------------------------------------------------------------------------------------------
	//! Upper case letters and digits only, at most 8.
	static string CleanCode(string code)
	{
		string up = code;
		up.ToUpper();
		string res;
		for (int i = 0; i < up.Length() && res.Length() < 8; i++)
		{
			string ch = up.Substring(i, 1);
			int a = ch.ToAscii();
			if ((a >= 48 && a <= 57) || (a >= 65 && a <= 90))
				res += ch;
		}

		return res;
	}

	//------------------------------------------------------------------------------------------------
	//! Integer argument; -1 when not a number.
	static int Int(string s)
	{
		if (!ROOT_AER_Util.IsInt(s))
			return -1;

		return s.ToInt();
	}

	//------------------------------------------------------------------------------------------------
	static bool IsNumber(string s)
	{
		string t = s.Trim();
		if (t.IsEmpty())
			return false;

		int dots;
		for (int i = 0; i < t.Length(); i++)
		{
			int a = t.Substring(i, 1).ToAscii();
			if (a == 46)
				dots++;
			else if (a == 45 && i == 0)
				continue;
			else if (a < 48 || a > 57)
				return false;
		}

		return dots <= 1;
	}

	//------------------------------------------------------------------------------------------------
	//! Comma or space separated list, trimmed, empty entries dropped.
	static array<string> List(string text)
	{
		string t = text;
		t.Replace(",", " ");
		t.Replace(";", " ");
		return ROOT_AER_Util.Words(t);
	}

	//------------------------------------------------------------------------------------------------
	static string Fmt(float v)
	{
		return ROOT_AER_Util.FormatFloat(v, 1);
	}
}

//! Server: who may use a device, and whether hacking tools are available.
class ROOT_RCW_Access
{
	//------------------------------------------------------------------------------------------------
	//! Device usable from one of the computers (link, public, identifier grant or backdoor).
	static bool CanUse(notnull array<ROOT_AER_ComputerComponent> computers, ROOT_RCW_Device d)
	{
		if (!d)
			return false;

		ROOT_RCW_Registry r = ROOT_RCW_Registry.Get();
		foreach (ROOT_AER_ComputerComponent c : computers)
		{
			string key = ROOT_RCW_Registry.KeyOf(c);
			if (key.IsEmpty())
				continue;

			ROOT_RCW_Station s = r.GetStation(c);
			if (s && s.m_bBackdoor)
				return true;

			if (d.m_aLinks.Contains(key))
				return true;

			if (d.m_bPublic && !d.m_aExcluded.Contains(key))
				return true;

			if (r.HasGrant(key, d))
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Devices of a type (NONE = all) usable from the computers. Hidden GPS trackers only with a grant.
	static void Accessible(notnull array<ROOT_AER_ComputerComponent> computers, int type, notnull array<ROOT_RCW_Device> result)
	{
		array<ROOT_RCW_Device> all = {};
		ROOT_RCW_Registry.Get().List(type, all);
		foreach (ROOT_RCW_Device d : all)
		{
			if (!CanUse(computers, d))
				continue;

			if (d.m_iType == ROOT_RCW_EType.GPS && d.m_bHidden && !Granted(computers, d))
				continue;

			result.Insert(d);
		}
	}

	//------------------------------------------------------------------------------------------------
	static bool Granted(notnull array<ROOT_AER_ComputerComponent> computers, ROOT_RCW_Device d)
	{
		foreach (ROOT_AER_ComputerComponent c : computers)
		{
			if (ROOT_RCW_Registry.Get().HasGrant(ROOT_RCW_Registry.KeyOf(c), d))
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Tools installed on one of the computers or on a drive mounted in one.
	static bool HasTools(notnull array<ROOT_AER_ComputerComponent> computers)
	{
		foreach (ROOT_AER_ComputerComponent c : computers)
		{
			if (ROOT_RCW_Tools.IsInstalled(c) || ROOT_RCW_Tools.UsbToolsPort(c) >= 0)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Resolves an id or identifier code argument. A granting code gives the operator access.
	//! Returns null with reason when unknown or not accessible.
	static ROOT_RCW_Device Resolve(notnull array<ROOT_AER_ComputerComponent> computers, int type, string arg, out string reason)
	{
		ROOT_RCW_Registry r = ROOT_RCW_Registry.Get();
		int id = ROOT_RCW_Util.Int(arg);
		if (id > 0)
		{
			ROOT_RCW_Device d = r.Find(type, id);
			if (!d || !CanUse(computers, d))
			{
				reason = string.Format("Error: %1 #%2 not found or not accessible.", ROOT_RCW_Type.Label(type), arg);
				return null;
			}

			return d;
		}

		string code = ROOT_RCW_Util.CleanCode(arg);
		ROOT_RCW_Device byCode = r.FindCode(code);
		if (code.IsEmpty() || !byCode || byCode.m_iType != type)
		{
			reason = string.Format("Error: '%1' is not a valid id or identifier.", arg);
			return null;
		}

		if (CanUse(computers, byCode))
			return byCode;

		if (!byCode.m_bCodeGrants)
		{
			reason = "Error: identifier gives no access.";
			return null;
		}

		if (ROOT_RCW_SettingsManager.Get().m_bIdentifierOnline && !IsOnline(computers))
		{
			reason = "Error: identifiers need a network connection.";
			return null;
		}

		r.Grant(ROOT_RCW_Registry.KeyOf(computers[0]), byCode);
		return byCode;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsOnline(notnull array<ROOT_AER_ComputerComponent> computers)
	{
		foreach (ROOT_AER_ComputerComponent c : computers)
		{
			ROOT_AER_NetworkComponent n = c.GetNetwork();
			if (n && n.IsConnected())
				return true;
		}

		return false;
	}
}

//! Server: battery cost of operations (Wh). The computer the device is linked to pays, else the operator.
class ROOT_RCW_Power
{
	//------------------------------------------------------------------------------------------------
	static float Cost(ROOT_RCW_Device d, float setting)
	{
		if (d && d.m_fCost >= 0)
			return d.m_fCost;

		return setting;
	}

	//------------------------------------------------------------------------------------------------
	static ROOT_AER_ComputerComponent Payer(ROOT_AER_ComputerComponent op, notnull array<ROOT_AER_ComputerComponent> computers, ROOT_RCW_Device d)
	{
		if (!d || !op)
			return op;

		if (d.m_aLinks.Contains(ROOT_RCW_Registry.KeyOf(op)))
			return op;

		foreach (ROOT_AER_ComputerComponent c : computers)
		{
			if (d.m_aLinks.Contains(ROOT_RCW_Registry.KeyOf(c)))
				return c;
		}

		return op;
	}

	//------------------------------------------------------------------------------------------------
	//! Wh left in the battery; -1 = unlimited (mains or no battery).
	static float Available(ROOT_AER_ComputerComponent c)
	{
		if (!c)
			return -1;

		ROOT_AER_PowerComponent p = c.GetPower();
		if (!p || p.GetCapacityKWh() <= 0 || p.HasExternalPower())
			return -1;

		return p.GetLevel() * p.GetCapacityKWh() * 1000;
	}

	//------------------------------------------------------------------------------------------------
	static bool Has(ROOT_AER_ComputerComponent c, float wh)
	{
		float a = Available(c);
		return a < 0 || a >= wh;
	}

	//------------------------------------------------------------------------------------------------
	static void Consume(ROOT_AER_ComputerComponent c, float wh)
	{
		if (!c || wh <= 0 || Available(c) < 0)
			return;

		ROOT_AER_PowerComponent p = c.GetPower();
		p.SetLevel(Math.Max(p.GetLevel() - wh / 1000 / p.GetCapacityKWh(), 0));
		ROOT_RCW_API.InvokeConsumePower(c, wh);
	}

	//------------------------------------------------------------------------------------------------
	static string Battery(ROOT_AER_ComputerComponent c)
	{
		float a = Available(c);
		if (a < 0)
			return "external power";

		ROOT_AER_PowerComponent p = c.GetPower();
		int pct = Math.Round(p.GetLevel() * 100);
		return ROOT_RCW_Util.Fmt(a) + " Wh (" + pct.ToString() + "%)";
	}
}
