//! Server: every registered device, laptop station, identifier code, access grant and Remote Access session.
class ROOT_RCW_Registry
{
	protected static ref ROOT_RCW_Registry s_Instance;

	protected ref map<string, ref ROOT_RCW_Device> m_mDevices = new map<string, ref ROOT_RCW_Device>();	//!< Key "type:id"
	protected ref map<string, ref ROOT_RCW_Station> m_mStations = new map<string, ref ROOT_RCW_Station>();
	protected ref map<string, string> m_mCodes = new map<string, string>();		//!< Code -> device key
	protected ref map<string, float> m_mGrants = new map<string, float>();		//!< "laptop|type:id" -> expiry (s)
	protected ref map<string, ROOT_AER_ComputerComponent> m_mHack = new map<string, ROOT_AER_ComputerComponent>();	//!< Operator laptop key -> target
	protected ref map<string, float> m_mHackActive = new map<string, float>();
	protected bool m_bTicking;

	//------------------------------------------------------------------------------------------------
	static ROOT_RCW_Registry Get()
	{
		if (!s_Instance)
			s_Instance = new ROOT_RCW_Registry();

		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		if (s_Instance)
			GetGame().GetCallqueue().Remove(s_Instance.Tick);

		s_Instance = null;
	}

	//------------------------------------------------------------------------------------------------
	static float Now()
	{
		if (!GetGame().GetWorld())
			return 0;

		return GetGame().GetWorld().GetWorldTime() / 1000.0;
	}

	// Laptops ---------------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	static string KeyOf(ROOT_AER_ComputerComponent c)
	{
		if (!c)
			return "";

		ROOT_AER_DeviceComponent d = ROOT_AER_DeviceComponent.Of(c.GetOwner());
		if (!d)
			return "";

		return "c" + d.GetRplId().AsString();
	}

	//------------------------------------------------------------------------------------------------
	ROOT_AER_ComputerComponent ComputerOf(string key)
	{
		array<ROOT_AER_ComputerComponent> all = {};
		ROOT_AER_Manager.Get().GetComputers(all);
		foreach (ROOT_AER_ComputerComponent c : all)
		{
			if (KeyOf(c) == key)
				return c;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	ROOT_RCW_Station GetStation(ROOT_AER_ComputerComponent c, bool create = false)
	{
		string key = KeyOf(c);
		if (key.IsEmpty())
			return null;

		ROOT_RCW_Station s = m_mStations.Get(key);
		if (!s && create)
		{
			s = new ROOT_RCW_Station();
			s.m_sKey = key;
			s.m_Computer = c;
			s.m_sName = c.GetHostname();
			m_mStations.Set(key, s);
		}

		return s;
	}

	//------------------------------------------------------------------------------------------------
	void GetStations(notnull array<ROOT_RCW_Station> result)
	{
		foreach (string k, ROOT_RCW_Station s : m_mStations)
		{
			result.Insert(s);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Display name of a laptop key.
	string LaptopName(string key)
	{
		ROOT_RCW_Station s = m_mStations.Get(key);
		if (s && !s.m_sName.IsEmpty())
			return s.m_sName;

		ROOT_AER_ComputerComponent c = ComputerOf(key);
		if (c)
			return c.GetHostname();

		return key;
	}

	//------------------------------------------------------------------------------------------------
	//! Laptops offered in Game Master link lists: stations, or every computer when the setting says so.
	void LinkableLaptops(notnull array<string> keys, notnull array<string> labels)
	{
		array<ROOT_AER_ComputerComponent> all = {};
		ROOT_AER_Manager.Get().GetComputers(all);
		bool every = ROOT_RCW_SettingsManager.Get().m_bListAllLaptops;
		foreach (ROOT_AER_ComputerComponent c : all)
		{
			string key = KeyOf(c);
			if (key.IsEmpty() || (!every && !m_mStations.Contains(key)))
				continue;

			keys.Insert(key);
			labels.Insert(LaptopName(key));
		}
	}

	// Devices ---------------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	//! New device with a free random id (1000-9999) of its type, or the given id when free.
	ROOT_RCW_Device Add(int type, IEntity entity, string name, int id = 0)
	{
		ROOT_RCW_Device d = new ROOT_RCW_Device();
		d.m_iType = type;
		d.m_Entity = entity;
		d.m_sName = name;
		if (entity)
			d.m_vPos = entity.GetOrigin();

		if (id <= 0 || m_mDevices.Contains(type.ToString() + ":" + id.ToString()))
			id = FreeId(type);

		d.m_iId = id;
		m_mDevices.Set(d.Key(), d);
		if (ROOT_RCW_SettingsManager.Get().m_bDeviceIdentifiers)
			SetCode(d, "");

		StartTick();
		ROOT_RCW_API.InvokeRegistered(d);
		return d;
	}

	//------------------------------------------------------------------------------------------------
	protected int FreeId(int type)
	{
		for (int i = 0; i < 200; i++)
		{
			int id = Math.RandomInt(1000, 10000);
			if (!m_mDevices.Contains(type.ToString() + ":" + id.ToString()))
				return id;
		}

		int n = 10000;
		while (m_mDevices.Contains(type.ToString() + ":" + n.ToString()))
		{
			n++;
		}

		return n;
	}

	//------------------------------------------------------------------------------------------------
	ROOT_RCW_Device Find(int type, int id)
	{
		return m_mDevices.Get(type.ToString() + ":" + id.ToString());
	}

	//------------------------------------------------------------------------------------------------
	ROOT_RCW_Device FindKey(string key)
	{
		return m_mDevices.Get(key);
	}

	//------------------------------------------------------------------------------------------------
	ROOT_RCW_Device FindByEntity(int type, IEntity e)
	{
		if (!e)
			return null;

		foreach (string k, ROOT_RCW_Device d : m_mDevices)
		{
			if (d.m_Entity == e && (type == ROOT_RCW_EType.NONE || d.m_iType == type))
				return d;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	void FindAllByEntity(IEntity e, notnull array<ROOT_RCW_Device> result)
	{
		foreach (string k, ROOT_RCW_Device d : m_mDevices)
		{
			if (e && d.m_Entity == e)
				result.Insert(d);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Devices of a type (NONE = all), ordered by type then id.
	void List(int type, notnull array<ROOT_RCW_Device> result)
	{
		for (int t = ROOT_RCW_EType.DOOR; t <= ROOT_RCW_EType.POWERGRID; t++)
		{
			if (type != ROOT_RCW_EType.NONE && t != type)
				continue;

			array<int> ids = {};
			foreach (string k, ROOT_RCW_Device d : m_mDevices)
			{
				if (d.m_iType == t)
					ids.Insert(d.m_iId);
			}

			ids.Sort();
			foreach (int id : ids)
			{
				result.Insert(Find(t, id));
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	void Remove(ROOT_RCW_Device d)
	{
		if (!d)
			return;

		if (!d.m_sCode.IsEmpty())
			m_mCodes.Remove(d.m_sCode);

		ROOT_RCW_Doors.Forget(d);
		ROOT_RCW_Gps.Forget(d);
		m_mDevices.Remove(d.Key());
	}

	//------------------------------------------------------------------------------------------------
	//! Links a device to laptops (replace: drop the old links first).
	void Link(ROOT_RCW_Device d, notnull array<string> laptops, bool replace = false)
	{
		if (replace)
			d.m_aLinks.Clear();

		foreach (string k : laptops)
		{
			if (!k.IsEmpty() && !d.m_aLinks.Contains(k))
				d.m_aLinks.Insert(k);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Public device: future laptops get access; laptops registered now are excluded unless listed.
	void SetPublic(ROOT_RCW_Device d, bool isPublic, bool futureOnly = false)
	{
		d.m_bPublic = isPublic;
		d.m_aExcluded.Clear();
		if (!isPublic || !futureOnly)
			return;

		foreach (string k, ROOT_RCW_Station s : m_mStations)
		{
			if (!d.m_aLinks.Contains(k))
				d.m_aExcluded.Insert(k);
		}
	}

	// Identifiers ------------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	//! Sets the code of a device; empty = new random code. Returns false when the code is taken.
	bool SetCode(ROOT_RCW_Device d, string code, bool grants = true)
	{
		code = ROOT_RCW_Util.CleanCode(code);
		if (code.IsEmpty())
			code = NewCode();

		string owner = m_mCodes.Get(code);
		if (!owner.IsEmpty() && owner != d.Key())
			return false;

		if (!d.m_sCode.IsEmpty())
			m_mCodes.Remove(d.m_sCode);

		d.m_sCode = code;
		d.m_bCodeGrants = grants;
		m_mCodes.Set(code, d.Key());
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected string NewCode()
	{
		string chars = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
		for (int tries = 0; tries < 100; tries++)
		{
			string c;
			for (int i = 0; i < 8; i++)
			{
				int k = Math.RandomInt(0, chars.Length());
				c += chars.Substring(k, 1);
			}

			if (!m_mCodes.Contains(c))
				return c;
		}

		return "X" + Math.RandomInt(1000000, 9999999).ToString();
	}

	//------------------------------------------------------------------------------------------------
	ROOT_RCW_Device FindCode(string code)
	{
		return FindKey(m_mCodes.Get(ROOT_RCW_Util.CleanCode(code)));
	}

	//------------------------------------------------------------------------------------------------
	void RevokeCode(ROOT_RCW_Device d)
	{
		string suffix = "|" + d.Key();
		array<string> drop = {};
		foreach (string k, float t : m_mGrants)
		{
			if (k.EndsWith(suffix))
				drop.Insert(k);
		}

		foreach (string gk : drop)
		{
			m_mGrants.Remove(gk);
		}
	}

	//------------------------------------------------------------------------------------------------
	void Grant(string laptop, ROOT_RCW_Device d)
	{
		m_mGrants.Set(laptop + "|" + d.Key(), Now() + ROOT_RCW_SettingsManager.Get().m_fIdentifierGrantSeconds);
	}

	//------------------------------------------------------------------------------------------------
	bool HasGrant(string laptop, ROOT_RCW_Device d)
	{
		string k = laptop + "|" + d.Key();
		float until;
		if (!m_mGrants.Find(k, until))
			return false;

		if (until >= Now())
			return true;

		m_mGrants.Remove(k);
		return false;
	}

	// Remote Access ----------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	ROOT_AER_ComputerComponent GetHackTarget(ROOT_AER_ComputerComponent op)
	{
		return m_mHack.Get(KeyOf(op));
	}

	//------------------------------------------------------------------------------------------------
	void SetHackTarget(ROOT_AER_ComputerComponent op, ROOT_AER_ComputerComponent target)
	{
		string k = KeyOf(op);
		if (!target)
		{
			m_mHack.Remove(k);
			m_mHackActive.Remove(k);
			return;
		}

		m_mHack.Set(k, target);
		m_mHackActive.Set(k, Now());
		StartTick();
	}

	//------------------------------------------------------------------------------------------------
	void TouchHack(ROOT_AER_ComputerComponent op)
	{
		string k = KeyOf(op);
		if (m_mHack.Contains(k))
			m_mHackActive.Set(k, Now());
	}

	//------------------------------------------------------------------------------------------------
	//! Computers whose access a command on exec, operated from op, may use: exec, op and op's Remote Access target.
	static void SessionComputers(ROOT_AER_ComputerComponent exec, ROOT_AER_ComputerComponent op, notnull array<ROOT_AER_ComputerComponent> result)
	{
		if (exec)
			result.Insert(exec);

		if (op && !result.Contains(op))
			result.Insert(op);

		ROOT_AER_ComputerComponent t = Get().GetHackTarget(op);
		if (t && !result.Contains(t))
			result.Insert(t);
	}

	// Cleanup ----------------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	protected void StartTick()
	{
		if (m_bTicking)
			return;

		m_bTicking = true;
		GetGame().GetCallqueue().CallLater(Tick, 10000, true);
	}

	protected float m_fLastCleanup;

	//------------------------------------------------------------------------------------------------
	//! Every 10 s: Remote Access sweep; cleanup pass at the setting interval.
	protected void Tick()
	{
		SweepHack();
		ROOT_RCW_Settings s = ROOT_RCW_SettingsManager.Get();
		if (!s.m_bCleanupEnabled || Now() - m_fLastCleanup < s.m_fCleanupInterval)
			return;

		m_fLastCleanup = Now();
		array<string> drop = {};
		foreach (string k, ROOT_RCW_Device d : m_mDevices)
		{
			if (d.m_Entity)
			{
				d.m_iStrikes = 0;
				continue;
			}

			if (d.m_iType == ROOT_RCW_EType.DATABASE || d.m_iType == ROOT_RCW_EType.GPS)
				continue;

			d.m_iStrikes++;
			if (d.m_iStrikes >= s.m_iCleanupStrikes)
				drop.Insert(k);
		}

		foreach (string dropKey : drop)
		{
			Remove(m_mDevices.Get(dropKey));
		}

		array<string> gone = {};
		foreach (string stationKey, ROOT_RCW_Station st : m_mStations)
		{
			if (!st.m_Computer)
				gone.Insert(stationKey);
		}

		foreach (string goneKey : gone)
		{
			m_mStations.Remove(goneKey);
			foreach (string dk, ROOT_RCW_Device linked : m_mDevices)
			{
				linked.m_aLinks.RemoveItem(goneKey);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Closes Remote Access sessions whose target is gone, off, unreachable or idle.
	protected void SweepHack()
	{
		array<string> drop = {};
		float idle = ROOT_RCW_SettingsManager.Get().m_fHackSshIdleTimeout;
		foreach (string k, ROOT_AER_ComputerComponent t : m_mHack)
		{
			ROOT_AER_ComputerComponent op = ComputerOf(k);
			string reason;
			if (!op || !ROOT_RCW_HackSsh.CanStay(op, t, reason) || (idle > 0 && Now() - m_mHackActive.Get(k) > idle))
				drop.Insert(k);
		}

		foreach (string hackKey : drop)
		{
			m_mHack.Remove(hackKey);
			m_mHackActive.Remove(hackKey);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Removes devices whose links point at no existing laptop. Returns the number of links removed.
	int ClearBrokenLinks()
	{
		int n;
		foreach (string k, ROOT_RCW_Device d : m_mDevices)
		{
			for (int i = d.m_aLinks.Count() - 1; i >= 0; i--)
			{
				if (!ComputerOf(d.m_aLinks[i]))
				{
					d.m_aLinks.Remove(i);
					n++;
				}
			}
		}

		return n;
	}
}
