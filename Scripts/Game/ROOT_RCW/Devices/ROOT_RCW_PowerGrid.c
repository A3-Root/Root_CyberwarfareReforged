//! Server: power grids. The effect area is a circle of m_fRadius around the generator, or the area
//! (m_vAreaCenter, half sizes m_fAreaA / m_fAreaB, m_fAreaAngle degrees, ellipse or rectangle).
class ROOT_RCW_PowerGrid
{
	static const ResourceName DEFAULT_EXPLOSION = "{564D57EA34A75775}Prefabs/Weapons/Warheads/Explosions/Explosion_Tnt_Medium.et";

	//------------------------------------------------------------------------------------------------
	static vector Center(ROOT_RCW_Device d)
	{
		if (d.m_fAreaA > 0)
			return d.m_vAreaCenter;

		return d.Pos();
	}

	//------------------------------------------------------------------------------------------------
	static bool InArea(ROOT_RCW_Device d, vector p)
	{
		vector c = Center(d);
		if (d.m_fAreaA <= 0)
			return vector.DistanceXZ(c, p) <= d.m_fRadius;

		float rad = d.m_fAreaAngle * Math.DEG2RAD;
		float dx = p[0] - c[0];
		float dz = p[2] - c[2];
		float lx = dx * Math.Cos(rad) - dz * Math.Sin(rad);
		float lz = dx * Math.Sin(rad) + dz * Math.Cos(rad);
		float b = d.m_fAreaB;
		if (b <= 0)
			b = d.m_fAreaA;

		if (d.m_bAreaRect)
			return Math.AbsFloat(lx) <= d.m_fAreaA && Math.AbsFloat(lz) <= b;

		return (lx * lx) / (d.m_fAreaA * d.m_fAreaA) + (lz * lz) / (b * b) <= 1;
	}

	//------------------------------------------------------------------------------------------------
	//! Lights the grid controls.
	static array<IEntity> Lights(ROOT_RCW_Device d)
	{
		array<IEntity> found = {};
		float r = d.m_fRadius;
		if (d.m_fAreaA > 0)
			r = Math.Max(d.m_fAreaA, d.m_fAreaB) * 1.42;

		ROOT_RCW_Lights.InArea(Center(d), r, d.m_aExcludedPrefabs, found);
		array<IEntity> res = {};
		foreach (IEntity e : found)
		{
			if (e != d.m_Entity && InArea(d, e.GetOrigin()))
				res.Insert(e);
		}

		return res;
	}

	//------------------------------------------------------------------------------------------------
	//! lights: the grid's lights when already queried, null = query now.
	static string Apply(ROOT_RCW_Device d, string action, array<IEntity> lights = null)
	{
		if (d.m_bDestroyed)
			return "Error: power grid destroyed.";

		if (!lights)
			lights = Lights(d);

		bool on = action == "on";
		foreach (IEntity e : lights)
		{
			if (e)
				ROOT_RCW_Lights.Set(e, on);
		}

		d.m_bOn = on;
		if (d.m_Entity && d.m_Entity.FindComponent(ROOT_AER_PowerComponent))
		{
			int state = ROOT_AER_EPowerState.OFF;
			if (on)
				state = ROOT_AER_EPowerState.ON;

			ROOT_AER_API.SetPowerState(d.m_Entity, state);
		}

		if (action == "overload")
		{
			d.m_bDestroyed = true;
			d.m_bOn = false;
			ResourceName boom = d.m_sExplosion;
			if (boom.IsEmpty())
				boom = DEFAULT_EXPLOSION;

			ROOT_RCW_Custom.SpawnAt(boom, d.Pos());
			if (d.m_Entity)
				ROOT_RCW_Vehicles.Destroy(d.m_Entity);
			return string.Format("Power grid #%1 overloaded: %2 lights out, generator destroyed.", d.m_iId, lights.Count());
		}

		return string.Format("Power grid #%1 %2: %3 lights affected.", d.m_iId, action, lights.Count());
	}

	//------------------------------------------------------------------------------------------------
	static string StateName(ROOT_RCW_Device d)
	{
		if (d.m_bDestroyed)
			return "Destroyed";

		if (d.m_bOn)
			return "On";

		return "Off";
	}
}

//! Server: custom devices. Effects run on the device object; ROOT_RCW_API.GetOnCustomDevice() lets scripts react.
class ROOT_RCW_Custom
{
	//------------------------------------------------------------------------------------------------
	static void Trigger(ROOT_RCW_Device d, bool activate, int playerId)
	{
		d.m_bActive = activate;
		int effect = d.m_iOffEffect;
		if (activate)
			effect = d.m_iOnEffect;

		Effect(d, effect);
		ROOT_RCW_API.InvokeCustom(d, activate, playerId);
	}

	//------------------------------------------------------------------------------------------------
	static void Effect(ROOT_RCW_Device d, int effect)
	{
		IEntity e = d.m_Entity;
		array<int> changed = {};
		switch (effect)
		{
			case ROOT_RCW_ECustomEffect.LIGHTS_ON: ROOT_RCW_Lights.Set(e, true); return;
			case ROOT_RCW_ECustomEffect.LIGHTS_OFF: ROOT_RCW_Lights.Set(e, false); return;
			case ROOT_RCW_ECustomEffect.DOORS_OPEN: ROOT_RCW_Doors.SetState(d, 0, ROOT_RCW_EDoorState.OPEN, false, changed); return;
			case ROOT_RCW_ECustomEffect.DOORS_CLOSE: ROOT_RCW_Doors.SetState(d, 0, ROOT_RCW_EDoorState.CLOSED, false, changed); return;
			case ROOT_RCW_ECustomEffect.DOORS_LOCK: ROOT_RCW_Doors.SetState(d, 0, ROOT_RCW_EDoorState.LOCKED, false, changed); return;
			case ROOT_RCW_ECustomEffect.DOORS_UNLOCK: ROOT_RCW_Doors.SetState(d, 0, ROOT_RCW_EDoorState.UNLOCKED, false, changed); return;
			case ROOT_RCW_ECustomEffect.ENGINE_ON: if (e) ROOT_RCW_Vehicles.Engine(e, true); return;
			case ROOT_RCW_ECustomEffect.ENGINE_OFF: if (e) ROOT_RCW_Vehicles.Engine(e, false); return;
			case ROOT_RCW_ECustomEffect.POWER_ON: if (e) ROOT_AER_API.SetPowerState(e, ROOT_AER_EPowerState.ON); return;
			case ROOT_RCW_ECustomEffect.POWER_OFF: if (e) ROOT_AER_API.SetPowerState(e, ROOT_AER_EPowerState.OFF); return;
			case ROOT_RCW_ECustomEffect.EXPLODE: SpawnAt(ROOT_RCW_PowerGrid.DEFAULT_EXPLOSION, d.Pos()); return;
			case ROOT_RCW_ECustomEffect.DELETE: if (e) SCR_EntityHelper.DeleteEntityAndChildren(e); return;
			case ROOT_RCW_ECustomEffect.SPAWN_PREFAB: SpawnAt(d.m_sEffectPrefab, d.Pos()); return;
		}
	}

	//------------------------------------------------------------------------------------------------
	static IEntity SpawnAt(ResourceName prefab, vector pos)
	{
		if (prefab.IsEmpty())
			return null;

		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
			return null;

		EntitySpawnParams p = new EntitySpawnParams();
		p.TransformMode = ETransformMode.WORLD;
		p.Transform[3] = pos;
		return GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), p);
	}
}

//! Server: database downloads into the AER filesystem (/Files/<name>), with the AER file encryption.
class ROOT_RCW_Database
{
	//------------------------------------------------------------------------------------------------
	//! "800MB", "2 GB", "512KB", "1000" (bytes). 0 = none.
	static int ParseSize(string text)
	{
		string t = text;
		t.Replace(" ", "");
		t.ToUpper();
		if (t.IsEmpty())
			return 0;

		float mult = 1;
		if (t.EndsWith("GB")) { mult = 1073741824; t = t.Substring(0, t.Length() - 2); }
		else if (t.EndsWith("MB")) { mult = 1048576; t = t.Substring(0, t.Length() - 2); }
		else if (t.EndsWith("KB")) { mult = 1024; t = t.Substring(0, t.Length() - 2); }
		else if (t.EndsWith("B")) { t = t.Substring(0, t.Length() - 1); }

		float v = t.ToFloat() * mult;
		if (v > 2000000000)
			v = 2000000000;

		return v;
	}

	//------------------------------------------------------------------------------------------------
	//! Download seconds to the computer and the size written to the file.
	static float Duration(ROOT_RCW_Device d, ROOT_AER_ComputerComponent c, out int bytes)
	{
		bytes = ParseSize(d.m_sVirtualSize);
		if (bytes <= 0)
		{
			bytes = d.m_sContent.Length();
			return Math.Max(d.m_iFileSize, 1);
		}

		float kbps = 1024;
		if (c && c.GetNetwork())
			kbps = ROOT_AER_NetworkSystem.Get().GetTransferSpeed(c.GetNetwork());

		if (kbps <= 0)
			return 1;

		return Math.Clamp(bytes / 1024.0 / kbps, 1, 3600);
	}

	//------------------------------------------------------------------------------------------------
	static string FileName(ROOT_RCW_Device d)
	{
		string n = d.m_sFileName;
		if (n.IsEmpty())
			n = d.m_sName;

		n.Replace("/", "_");
		n.Replace(" ", "_");
		if (n.IsEmpty())
			n = "database_" + d.m_iId.ToString();

		return n;
	}

	//------------------------------------------------------------------------------------------------
	//! Writes the file. Returns the path, empty on failure with reason.
	static string Write(ROOT_RCW_Device d, ROOT_AER_ComputerComponent c, string user, int bytes, int playerId, out string reason)
	{
		if (!c || !c.GetFilesystem())
		{
			reason = "Error: no filesystem.";
			return "";
		}

		string err;
		ROOT_AER_Filesystem fs = c.GetFilesystem();
		if (!fs.Exists("/Files"))
			fs.CreateDir("/Files", "root", "root", 63, err, true);

		string path = "/Files/" + FileName(d);
		int size = -1;
		if (ROOT_RCW_Database.ParseSize(d.m_sVirtualSize) > 0)
			size = bytes;

		if (!ROOT_AER_API.AddFile(c.GetOwner(), path, d.m_sContent, user, "rw-r--", d.m_iEncryption, d.m_sEncryptionKey, "", size))
		{
			reason = "Error: " + ROOT_AER_API.GetLastError();
			return "";
		}

		ROOT_RCW_API.InvokeDownloaded(d, c, playerId);
		if (d.m_iExecCustom > 0)
		{
			ROOT_RCW_Device custom = ROOT_RCW_Registry.Get().Find(ROOT_RCW_EType.CUSTOM, d.m_iExecCustom);
			if (custom)
				ROOT_RCW_Custom.Trigger(custom, true, playerId);
		}

		return path;
	}
}
