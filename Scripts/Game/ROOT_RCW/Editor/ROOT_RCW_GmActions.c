//! Server: Cyber Warfare Game Master actions. Fields() describes a form, Execute() applies the values (field order).
//! Targets: selected objects, the object nearest to the cursor, or all objects in a radius around it.
class ROOT_RCW_GmActions
{
	//------------------------------------------------------------------------------------------------
	static void List(notnull array<string> keys, notnull array<string> labels)
	{
		array<string> t = {
			"rcw_tools", "Add hacking tools",
			"rcw_rmtools", "Remove hacking tools",
			"rcw_laptop", "Register laptop",
			"rcw_doors", "Add doors",
			"rcw_lights", "Add lights",
			"rcw_vehicle", "Add vehicle / drone",
			"rcw_database", "Add database file",
			"rcw_gps", "Add GPS tracker",
			"rcw_grid", "Add power grid",
			"rcw_custom", "Add custom device",
			"rcw_access", "Device access",
			"rcw_copylinks", "Copy device links",
			"rcw_identifier", "Device identifiers",
			"rcw_hidden", "Hidden GPS trackers",
			"rcw_remove", "Remove devices",
			"rcw_clearlinks", "Clear broken links",
			"rcw_costs", "Power costs",
			"rcw_settings", "Settings",
			"rcw_cipher", "Cipher"
		};

		for (int i = 0; i + 1 < t.Count(); i += 2)
		{
			keys.Insert(t[i]);
			labels.Insert(t[i + 1]);
		}
	}

	//------------------------------------------------------------------------------------------------
	static string Label(string key)
	{
		array<string> keys = {};
		array<string> labels = {};
		List(keys, labels);
		int i = keys.Find(key);
		if (i < 0)
			return key;

		return labels[i];
	}

	//------------------------------------------------------------------------------------------------
	static bool HasFields(string key)
	{
		return key != "rcw_rmtools" && key != "rcw_clearlinks";
	}

	//------------------------------------------------------------------------------------------------
	//! GM_QUERY [key, targets, pos] / GM_EXEC [key, targets, pos, values].
	static void OnRequest(int playerId, int op, array<string> f, array<RplId> ids = null)
	{
		if (!ROOT_AER_GmActions.IsGameMaster(playerId) || f.Count() < 3 || f[0].Length() > 32)
			return;

		string key = f[0];
		array<IEntity> ents = {};
		foreach (string eref : ROOT_AER_Codec.SplitSub(f[1]))
		{
			IEntity e = ROOT_RCW_Ref.Resolve(eref);
			if (e && !ents.Contains(e))
				ents.Insert(e);
		}

		if (ids)
		{
			foreach (RplId id : ids)
			{
				RplComponent rpl = RplComponent.Cast(Replication.FindItem(id));
				if (rpl && rpl.GetEntity() && !ents.Contains(rpl.GetEntity()))
					ents.Insert(rpl.GetEntity());
			}
		}

		vector pos = ROOT_RCW_Ref.Pos(f[2]);
		if (op == ROOT_RCW_EOp.GM_QUERY)
		{
			array<ref ROOT_AER_GmField> fields = {};
			string title = Label(key);
			Fields(key, ents, pos, fields);
			array<string> reply = {key, title, ROOT_AER_GmField.Pack(fields)};
			ROOT_RCW_Net.SendToPlayer(playerId, ROOT_RCW_EOp.GM_FIELDS, ROOT_AER_Codec.Join(reply));
			return;
		}

		array<string> values = {};
		if (f.Count() > 3 && !f[3].IsEmpty())
			values = ROOT_AER_Codec.SplitSub(f[3]);

		ROOT_RCW_Net.Notify(playerId, Label(key) + ": " + Execute(key, ents, pos, values));
	}

	// Field helpers ----------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	protected static ROOT_AER_GmField F(notnull array<ref ROOT_AER_GmField> fields, ROOT_AER_EGmField kind, string label, string value)
	{
		ROOT_AER_GmField f = ROOT_AER_GmField.Make(kind, label, value);
		fields.Insert(f);
		return f;
	}

	//------------------------------------------------------------------------------------------------
	protected static ROOT_AER_GmField T(notnull array<ref ROOT_AER_GmField> fields, string label, bool value)
	{
		ROOT_AER_GmField f = ROOT_AER_GmField.Toggle(label, value);
		fields.Insert(f);
		return f;
	}

	//------------------------------------------------------------------------------------------------
	protected static ROOT_AER_GmField C(notnull array<ref ROOT_AER_GmField> fields, string label, notnull array<string> values, notnull array<string> labels, string value)
	{
		ROOT_AER_GmField f = ROOT_AER_GmField.Choice(label, values, labels, value);
		fields.Insert(f);
		return f;
	}

	//------------------------------------------------------------------------------------------------
	//! Field 0: radius around the cursor; 0 = the selected objects, else the nearest one to the cursor.
	protected static void TargetFields(notnull array<ref ROOT_AER_GmField> fields)
	{
		F(fields, ROOT_AER_EGmField.TEXT, "Radius around the cursor m (0 = selected objects, else the nearest)", "0");
	}

	//------------------------------------------------------------------------------------------------
	//! Access choice: public, future laptops only, none, or one laptop.
	protected static void AccessField(notnull array<ref ROOT_AER_GmField> fields, string label = "Access")
	{
		array<string> v = {"public", "future", "none"};
		array<string> l = {"Public (all laptops)", "Public, future laptops only", "No access yet"};
		ROOT_RCW_Registry.Get().LinkableLaptops(v, l);
		for (int i = 3; i < l.Count(); i++)
		{
			l[i] = "Linked to " + l[i];
		}

		C(fields, label, v, l, "public");
	}

	//------------------------------------------------------------------------------------------------
	protected static void ApplyAccess(ROOT_RCW_Device d, string value, bool replace = false)
	{
		ROOT_RCW_Registry r = ROOT_RCW_Registry.Get();
		if (replace)
		{
			d.m_aLinks.Clear();
			r.SetPublic(d, false);
		}

		if (value == "public")
			r.SetPublic(d, true);
		else if (value == "future")
			r.SetPublic(d, true, true);
		else if (value != "none" && !value.IsEmpty())
		{
			array<string> k = {value};
			r.Link(d, k);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static string V(array<string> v, int i)
	{
		if (i < v.Count())
			return v[i];

		return "";
	}

	//------------------------------------------------------------------------------------------------
	protected static float N(array<string> v, int i, float def)
	{
		string s = V(v, i).Trim();
		if (!ROOT_RCW_Util.IsNumber(s))
			return def;

		return s.ToFloat();
	}

	//------------------------------------------------------------------------------------------------
	protected static bool B(array<string> v, int i)
	{
		return V(v, i) == "1";
	}

	// Targets ----------------------------------------------------------------------------------------

	static const float MAX_RADIUS = 500;	//!< Largest radius of area registration (m)
	static const float NEAREST = 30;	//!< Search range of "nearest to the cursor" (m)
	protected static int s_iFilter;
	protected static ref array<IEntity> s_aFound = {};

	//------------------------------------------------------------------------------------------------
	static bool Applies(int type, IEntity e)
	{
		if (!e || (ChimeraCharacter.Cast(e) != null && type != ROOT_RCW_EType.GPS && type != ROOT_RCW_EType.CUSTOM))
			return false;

		switch (type)
		{
			case ROOT_RCW_EType.DOOR: return ROOT_RCW_Doors.Count(e) > 0 && e.GetParent() == null;
			case ROOT_RCW_EType.LIGHT: return ROOT_RCW_Lights.IsLight(e) && !ROOT_RCW_Vehicles.IsVehicle(e);
			case ROOT_RCW_EType.VEHICLE:
			case ROOT_RCW_EType.DRONE: return ROOT_RCW_Vehicles.IsVehicle(e);
			case ROOT_RCW_EType.GPS: return ChimeraCharacter.Cast(e) != null || ROOT_RCW_Vehicles.IsVehicle(e) || e.FindComponent(SCR_EditableEntityComponent) != null;
			case ROOT_RCW_EType.POWERGRID: return e.GetParent() == null && (e.FindComponent(ROOT_AER_PowerComponent) != null || IsPlaced(e));
			case ROOT_RCW_EType.CUSTOM: return e.GetParent() == null && IsPlaced(e);
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Mission or Game Master object (editable or replicated), not terrain clutter.
	static bool IsPlaced(IEntity e)
	{
		return e.FindComponent(SCR_EditableEntityComponent) != null || e.FindComponent(RplComponent) != null;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Collect(IEntity e)
	{
		if (Applies(s_iFilter, e) && !s_aFound.Contains(e))
			s_aFound.Insert(e);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Target entities of a device type: radius > 0 = every match within it; else the matching selected objects;
	//! else the match nearest to the cursor within NEAREST m.
	static void Targets(int type, notnull array<IEntity> ents, vector pos, float radius, notnull array<IEntity> result)
	{
		if (radius <= 0)
		{
			foreach (IEntity sel : ents)
			{
				if (sel && Applies(type, sel) && !result.Contains(sel))
					result.Insert(sel);
			}

			if (!result.IsEmpty())
				return;
		}

		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return;

		float range = radius;
		if (range <= 0)
			range = NEAREST;

		s_iFilter = type;
		s_aFound.Clear();
		world.QueryEntitiesBySphere(pos, Math.Clamp(range, 1, MAX_RADIUS), Collect, null, EQueryEntitiesFlags.ALL);
		if (radius > 0)
		{
			foreach (IEntity found : s_aFound)
			{
				if (found)
					result.Insert(found);
			}

			s_aFound.Clear();
			return;
		}

		IEntity best;
		float bestDist = range + 1;
		foreach (IEntity cand : s_aFound)
		{
			if (!cand)
				continue;

			float dist = vector.Distance(cand.GetOrigin(), pos);
			if (dist < bestDist)
			{
				bestDist = dist;
				best = cand;
			}
		}

		s_aFound.Clear();
		if (best)
			result.Insert(best);
	}

	//------------------------------------------------------------------------------------------------
	//! Registered devices on the selected objects, else within radius of the cursor.
	protected static void DevicesAt(notnull array<IEntity> ents, vector pos, float radius, notnull array<ROOT_RCW_Device> result)
	{
		ROOT_RCW_Registry r = ROOT_RCW_Registry.Get();
		if (!ents.IsEmpty())
		{
			foreach (IEntity e : ents)
			{
				if (e)
					r.FindAllByEntity(e, result);
			}

			return;
		}

		array<ROOT_RCW_Device> all = {};
		r.List(ROOT_RCW_EType.NONE, all);
		foreach (ROOT_RCW_Device d : all)
		{
			if (vector.Distance(d.Pos(), pos) <= radius)
				result.Insert(d);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Selected AER computers / flash drives; none selected = the one nearest to the cursor within NEAREST m.
	static void LaptopTargets(notnull array<IEntity> ents, vector pos, bool drives, notnull array<IEntity> result)
	{
		foreach (IEntity sel : ents)
		{
			if (sel && (ROOT_AER_ComputerComponent.Of(sel) || (drives && ROOT_AER_UsbDriveComponent.Of(sel))))
				result.Insert(sel);
		}

		if (!result.IsEmpty())
			return;

		IEntity best;
		float bestDist = NEAREST + 1;
		array<ROOT_AER_DeviceComponent> devices = ROOT_AER_Manager.Get().GetDevices();
		foreach (ROOT_AER_DeviceComponent dc : devices)
		{
			if (!dc || !dc.GetOwner())
				continue;

			IEntity owner = dc.GetOwner();
			if (!ROOT_AER_ComputerComponent.Of(owner) && !(drives && ROOT_AER_UsbDriveComponent.Of(owner)))
				continue;

			float dist = vector.Distance(owner.GetOrigin(), pos);
			if (dist < bestDist)
			{
				bestDist = dist;
				best = owner;
			}
		}

		if (best)
			result.Insert(best);
	}

	//------------------------------------------------------------------------------------------------
	protected static ROOT_AER_ComputerComponent FirstComputer(notnull array<IEntity> ents, vector pos)
	{
		array<IEntity> laptops = {};
		LaptopTargets(ents, pos, false, laptops);
		if (laptops.IsEmpty())
			return null;

		return ROOT_AER_ComputerComponent.Of(laptops[0]);
	}

	// Forms ------------------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	static void Fields(string key, notnull array<IEntity> ents, vector pos, notnull array<ref ROOT_AER_GmField> fields)
	{
		ROOT_RCW_Settings s = ROOT_RCW_SettingsManager.Get();
		bool sel = !ents.IsEmpty();
		switch (key)
		{
			case "rcw_tools":
			{
				F(fields, ROOT_AER_EGmField.TEXT, "Tools directory (laptop)", s.m_sDefaultToolsPath);
				T(fields, "Debug backdoor: every device accessible", false);
				return;
			}

			case "rcw_laptop":
			{
				ROOT_AER_ComputerComponent c = FirstComputer(ents, pos);
				string name;
				if (c)
					name = c.GetHostname();

				F(fields, ROOT_AER_EGmField.TEXT, "Laptop name (empty = hostname)", name);
				return;
			}

			case "rcw_doors":
			{
				TargetFields(fields);
				F(fields, ROOT_AER_EGmField.TEXT, "Name (empty = object name)", "");
				array<string> sv = {"-1", "0", "1", "2", "3", "4", "5"};
				array<string> sl = {"Setting default", "Unchanged", "Open", "Closed", "Locked open", "Locked closed", "Unlocked"};
				C(fields, "Start state", sv, sl, "-1");
				AccessField(fields);
				T(fields, "Show location in listings", true);
				F(fields, ROOT_AER_EGmField.TEXT, "Cost per door Wh (empty = setting)", "");
				return;
			}

			case "rcw_lights":
			{
				TargetFields(fields);
				F(fields, ROOT_AER_EGmField.TEXT, "Name (empty = object name)", "");
				AccessField(fields);
				T(fields, "Show location in listings", true);
				F(fields, ROOT_AER_EGmField.TEXT, "Cost Wh (empty = setting)", "");
				return;
			}

			case "rcw_vehicle":
			{
				TargetFields(fields);
				F(fields, ROOT_AER_EGmField.TEXT, "Name (empty = object name)", "");
				T(fields, "Drone (changedrone / disabledrone)", false);
				AccessField(fields);
				T(fields, "Show location in listings", true);
				F(fields, ROOT_AER_EGmField.TEXT, "Cost Wh (empty = setting)", "");
				T(fields, "Fuel control", true);
				T(fields, "Speed control", true);
				T(fields, "Brakes control", true);
				T(fields, "Lights control", true);
				T(fields, "Engine control", true);
				T(fields, "Alarm control", true);
				F(fields, ROOT_AER_EGmField.TEXT, "Fuel min-max %", "0-100");
				F(fields, ROOT_AER_EGmField.TEXT, "Speed min-max km/h", "-50-50");
				F(fields, ROOT_AER_EGmField.TEXT, "Brakes min-max m/s2", "1-10");
				F(fields, ROOT_AER_EGmField.TEXT, "Lights max toggles / cooldown s", "0/0");
				F(fields, ROOT_AER_EGmField.TEXT, "Engine max toggles / cooldown s", "0/0");
				F(fields, ROOT_AER_EGmField.TEXT, "Alarm min-max s", "1-30");
				return;
			}

			case "rcw_database":
			{
				F(fields, ROOT_AER_EGmField.TEXT, "File name", "intel.txt");
				F(fields, ROOT_AER_EGmField.MULTILINE, "Content", "");
				F(fields, ROOT_AER_EGmField.TEXT, "Download seconds", "10");
				F(fields, ROOT_AER_EGmField.TEXT, "Virtual size (e.g. 800MB, empty = none)", "");
				array<string> ev = {};
				array<string> el = {};
				for (int a = 0; a < ROOT_AER_Encryption.COUNT; a++)
				{
					ev.Insert(a.ToString());
					el.Insert(ROOT_AER_Encryption.Label(a));
				}

				C(fields, "Encryption", ev, el, "0");
				F(fields, ROOT_AER_EGmField.TEXT, "Key (empty = default)", "").ShowIf(4, "1 2 3 4 5 6 9 10 15");
				F(fields, ROOT_AER_EGmField.TEXT, "Activate custom device id after download (empty = none)", "");
				AccessField(fields);
				T(fields, "On the selected object (else no location)", sel);
				return;
			}

			case "rcw_gps":
			{
				TargetFields(fields);
				F(fields, ROOT_AER_EGmField.TEXT, "Name", "GPS Tracker");
				F(fields, ROOT_AER_EGmField.TEXT, "Tracking time s", "60");
				F(fields, ROOT_AER_EGmField.TEXT, "Update every s", "5");
				F(fields, ROOT_AER_EGmField.TEXT, "Last ping stays s", "30");
				F(fields, ROOT_AER_EGmField.TEXT, "Marker text (empty = name)", "");
				T(fields, "Can be tracked again", true);
				T(fields, "Hidden (identifier code only)", false);
				F(fields, ROOT_AER_EGmField.TEXT, "Also show to factions (keys, comma separated)", "");
				AccessField(fields);
				F(fields, ROOT_AER_EGmField.TEXT, "Cost Wh (empty = setting)", "");
				return;
			}

			case "rcw_grid":
			{
				TargetFields(fields);
				F(fields, ROOT_AER_EGmField.TEXT, "Name", "Power Grid");
				F(fields, ROOT_AER_EGmField.TEXT, "Effect radius m (circle around the generator)", "100");
				T(fields, "Effect area at the cursor instead", false);
				F(fields, ROOT_AER_EGmField.TEXT, "Area half size A m", "100").ShowIf(3, "1");
				F(fields, ROOT_AER_EGmField.TEXT, "Area half size B m", "100").ShowIf(3, "1");
				F(fields, ROOT_AER_EGmField.TEXT, "Area angle deg", "0").ShowIf(3, "1");
				T(fields, "Rectangle (else ellipse)", false).ShowIf(3, "1");
				T(fields, "Overload allowed (explosion)", true);
				F(fields, ROOT_AER_EGmField.TEXT, "Explosion prefab (empty = default)", "");
				F(fields, ROOT_AER_EGmField.TEXT, "Excluded prefab names (comma separated)", "");
				AccessField(fields);
				F(fields, ROOT_AER_EGmField.TEXT, "Cost Wh (empty = setting)", "");
				return;
			}

			case "rcw_custom":
			{
				TargetFields(fields);
				F(fields, ROOT_AER_EGmField.TEXT, "Name", "Custom Device");
				array<string> cv = {};
				array<string> cl = {};
				ROOT_RCW_Type.CustomEffects(cv, cl);
				C(fields, "On activate", cv, cl, "0");
				C(fields, "On deactivate", cv, cl, "0");
				F(fields, ROOT_AER_EGmField.TEXT, "Spawn prefab (effect Spawn prefab)", "");
				AccessField(fields);
				T(fields, "Show location in listings", true);
				F(fields, ROOT_AER_EGmField.TEXT, "Cost Wh (empty = setting)", "");
				return;
			}

			case "rcw_access":
			{
				F(fields, ROOT_AER_EGmField.TEXT, "Radius m around the cursor (no selection)", "10");
				AccessField(fields, "New access (replaces links and public)");
				T(fields, "Replace (else add)", true);
				return;
			}

			case "rcw_copylinks":
			{
				array<string> lv = {};
				array<string> ll = {};
				ROOT_RCW_Registry.Get().LinkableLaptops(lv, ll);
				if (lv.IsEmpty())
				{
					lv.Insert("");
					ll.Insert("No laptops");
				}

				C(fields, "From laptop", lv, ll, lv[0]);
				C(fields, "To laptop", lv, ll, lv[lv.Count() - 1]);
				T(fields, "Replace the target's links", false);
				return;
			}

			case "rcw_identifier":
			{
				array<ROOT_RCW_Device> devs = {};
				DevicesAt(ents, pos, 10, devs);
				string text;
				array<ROOT_RCW_Device> all = {};
				if (devs.IsEmpty())
					ROOT_RCW_Registry.Get().List(ROOT_RCW_EType.NONE, all);
				else
					all.Copy(devs);

				foreach (ROOT_RCW_Device d : all)
				{
					string g = "no";
					if (d.m_bCodeGrants)
						g = "yes";

					text += string.Format("%1 #%2 %3: %4 (grants %5) grid %6\n", ROOT_RCW_Type.Label(d.m_iType), d.m_iId, d.m_sName, d.m_sCode, g, d.Grid());
				}

				if (text.IsEmpty())
					text = "No registered devices.";

				F(fields, ROOT_AER_EGmField.MULTILINE, "Devices (read only)", text);
				F(fields, ROOT_AER_EGmField.TEXT, "New code for the devices here (empty = keep, * = random)", "");
				T(fields, "Code grants access", true);
				T(fields, "Revoke granted access", false);
				return;
			}

			case "rcw_hidden":
			{
				array<ROOT_RCW_Device> gps = {};
				ROOT_RCW_Registry.Get().List(ROOT_RCW_EType.GPS, gps);
				string list;
				foreach (ROOT_RCW_Device tracker : gps)
				{
					if (tracker.m_bHidden)
						list += string.Format("#%1 %2: %3, %4, grid %5\n", tracker.m_iId, tracker.m_sName, tracker.m_sCode, tracker.m_sStatus, tracker.Grid());
				}

				if (list.IsEmpty())
					list = "No hidden trackers.";

				F(fields, ROOT_AER_EGmField.MULTILINE, "Hidden trackers (read only)", list);
				F(fields, ROOT_AER_EGmField.TEXT, "Tracker ids to unhide (comma separated)", "");
				return;
			}

			case "rcw_remove":
			{
				F(fields, ROOT_AER_EGmField.TEXT, "Radius m around the cursor (no selection)", "10");
				array<string> tv = {"0"};
				array<string> tl = {"All types"};
				for (int t = ROOT_RCW_EType.DOOR; t <= ROOT_RCW_EType.POWERGRID; t++)
				{
					tv.Insert(t.ToString());
					tl.Insert(ROOT_RCW_Type.Label(t));
				}

				C(fields, "Type", tv, tl, "0");
				return;
			}

			case "rcw_costs":
			case "rcw_settings":
			{
				array<string> keys = {};
				SettingKeys(key, keys);
				foreach (string k : keys)
				{
					F(fields, ROOT_AER_EGmField.TEXT, k, s.GetNumber(k).ToString());
				}

				return;
			}

			case "rcw_cipher":
			{
				array<string> mv = {"encrypt", "decrypt"};
				C(fields, "Mode", mv, mv, "encrypt");
				array<string> av = {};
				array<string> al = {};
				for (int b = 1; b < ROOT_AER_Encryption.COUNT; b++)
				{
					av.Insert(b.ToString());
					al.Insert(ROOT_AER_Encryption.Label(b));
				}

				C(fields, "Algorithm", av, al, "1");
				F(fields, ROOT_AER_EGmField.TEXT, "Key (empty = default)", "");
				F(fields, ROOT_AER_EGmField.MULTILINE, "Text", "");
				return;
			}
		}
	}

	// Execute ----------------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	//! Parses "a-b" (a may be negative) into min / max.
	protected static void Range(string text, inout float lo, inout float hi)
	{
		string t = text.Trim();
		if (t.Length() < 3)
			return;

		int sep = t.IndexOfFrom(1, "-");
		if (sep < 1 || sep >= t.Length() - 1)
			return;

		lo = t.Substring(0, sep).ToFloat();
		hi = t.Substring(sep + 1, t.Length() - sep - 1).ToFloat();
	}

	//------------------------------------------------------------------------------------------------
	//! Parses "count/seconds".
	protected static void Pair(string text, inout int a, inout float b)
	{
		array<string> p = {};
		text.Split("/", p, true);
		if (p.Count() > 0)
			a = p[0].ToInt();

		if (p.Count() > 1)
			b = p[1].ToFloat();
	}

	//------------------------------------------------------------------------------------------------
	protected static void Common(ROOT_RCW_Device d, string name, string access, bool location, string cost)
	{
		if (!d)
			return;

		if (!name.IsEmpty())
			d.m_sName = name;

		ApplyAccess(d, access);
		d.m_bAllowLocation = location;
		if (ROOT_RCW_Util.IsNumber(cost))
			d.m_fCost = cost.ToFloat();
	}

	//------------------------------------------------------------------------------------------------
	static string Execute(string key, notnull array<IEntity> ents, vector pos, notnull array<string> v)
	{
		switch (key)
		{
			case "rcw_tools": return ExecTools(ents, pos, v);
			case "rcw_rmtools": return ExecRemoveTools(ents, pos);
			case "rcw_laptop": return ExecLaptop(ents, pos, v);
			case "rcw_doors": return ExecDoors(ents, pos, v);
			case "rcw_lights": return ExecLights(ents, pos, v);
			case "rcw_vehicle": return ExecVehicle(ents, pos, v);
			case "rcw_database": return ExecDatabase(ents, v);
			case "rcw_gps": return ExecGps(ents, pos, v);
			case "rcw_grid": return ExecGrid(ents, pos, v);
			case "rcw_custom": return ExecCustom(ents, pos, v);
			case "rcw_access": return ExecAccess(ents, pos, v);
			case "rcw_copylinks": return ExecCopyLinks(v);
			case "rcw_identifier": return ExecIdentifier(ents, pos, v);
			case "rcw_hidden": return ExecHidden(v);
			case "rcw_remove": return ExecRemove(ents, pos, v);
			case "rcw_clearlinks": return string.Format("%1 broken link(s) removed.", ROOT_RCW_Registry.Get().ClearBrokenLinks());
			case "rcw_costs":
			case "rcw_settings": return ExecCosts(key, v);
			case "rcw_cipher": return ExecCipher(v);
		}

		return "unknown action.";
	}

	//------------------------------------------------------------------------------------------------
	protected static string ExecTools(notnull array<IEntity> ents, vector pos, notnull array<string> v)
	{
		array<IEntity> targets = {};
		LaptopTargets(ents, pos, true, targets);
		int count;
		foreach (IEntity ent : targets)
		{
			if (ent && ROOT_RCW_API.AddHackingTools(ent, V(v, 0), B(v, 1)))
				count++;
		}

		if (count == 0)
			return "no laptop or flash drive selected or within 30 m of the cursor.";

		return string.Format("tools installed on %1 device(s).", count);
	}

	//------------------------------------------------------------------------------------------------
	protected static string ExecRemoveTools(notnull array<IEntity> ents, vector pos)
	{
		array<IEntity> targets = {};
		LaptopTargets(ents, pos, false, targets);
		int count;
		foreach (IEntity ent : targets)
		{
			if (ent && ROOT_RCW_API.RemoveHackingTools(ent))
				count++;
		}

		return string.Format("tools removed from %1 laptop(s).", count);
	}

	//------------------------------------------------------------------------------------------------
	protected static string ExecLaptop(notnull array<IEntity> ents, vector pos, notnull array<string> v)
	{
		array<IEntity> targets = {};
		LaptopTargets(ents, pos, false, targets);
		int count;
		foreach (IEntity ent : targets)
		{
			if (ent && ROOT_RCW_API.RegisterLaptop(ent, V(v, 0)))
				count++;
		}

		if (count == 0)
			return "no laptop selected or within 30 m of the cursor.";

		return string.Format("%1 laptop(s) registered.", count);
	}

	//------------------------------------------------------------------------------------------------
	//! 0 radius, 1 name, 2 start state, 3 access, 4 location, 5 cost
	protected static string ExecDoors(notnull array<IEntity> ents, vector pos, notnull array<string> v)
	{
		array<IEntity> targets = {};
		Targets(ROOT_RCW_EType.DOOR, ents, pos, N(v, 0, 0), targets);
		int count;
		foreach (IEntity ent : targets)
		{
			ROOT_RCW_Device dev = ROOT_RCW_API.AddDoors(ent, "", V(v, 2).ToInt());
			if (!dev)
				continue;

			Common(dev, V(v, 1), V(v, 3), B(v, 4), V(v, 5));
			count++;
		}

		return Added(count, ROOT_RCW_EType.DOOR, targets);
	}

	//------------------------------------------------------------------------------------------------
	//! 0 radius, 1 name, 2 access, 3 location, 4 cost
	protected static string ExecLights(notnull array<IEntity> ents, vector pos, notnull array<string> v)
	{
		array<IEntity> targets = {};
		Targets(ROOT_RCW_EType.LIGHT, ents, pos, N(v, 0, 0), targets);
		int count;
		foreach (IEntity ent : targets)
		{
			ROOT_RCW_Device dev = ROOT_RCW_API.AddLight(ent);
			if (!dev)
				continue;

			Common(dev, V(v, 1), V(v, 2), B(v, 3), V(v, 4));
			count++;
		}

		return Added(count, ROOT_RCW_EType.LIGHT, targets);
	}

	//------------------------------------------------------------------------------------------------
	//! 0 radius, 1 name, 2 drone, 3 access, 4 location, 5 cost, 6-11 controls, 12-17 limits
	protected static string ExecVehicle(notnull array<IEntity> ents, vector pos, notnull array<string> v)
	{
		bool drone = B(v, 2);
		int vtype = ROOT_RCW_EType.VEHICLE;
		if (drone)
			vtype = ROOT_RCW_EType.DRONE;

		array<IEntity> targets = {};
		Targets(vtype, ents, pos, N(v, 0, 0), targets);
		int count;
		foreach (IEntity ent : targets)
		{
			ROOT_RCW_Device dev = ROOT_RCW_API.AddVehicle(ent, drone);
			if (!dev)
				continue;

			Common(dev, V(v, 1), V(v, 3), B(v, 4), V(v, 5));
			dev.m_bFuel = B(v, 6);
			dev.m_bSpeed = B(v, 7);
			dev.m_bBrakes = B(v, 8);
			dev.m_bLights = B(v, 9);
			dev.m_bEngine = B(v, 10);
			dev.m_bAlarm = B(v, 11);
			float lo = dev.m_fFuelMin;
			float hi = dev.m_fFuelMax;
			Range(V(v, 12), lo, hi);
			dev.m_fFuelMin = lo;
			dev.m_fFuelMax = hi;
			lo = dev.m_fSpeedMin;
			hi = dev.m_fSpeedMax;
			Range(V(v, 13), lo, hi);
			dev.m_fSpeedMin = lo;
			dev.m_fSpeedMax = hi;
			lo = dev.m_fBrakesMin;
			hi = dev.m_fBrakesMax;
			Range(V(v, 14), lo, hi);
			dev.m_fBrakesMin = lo;
			dev.m_fBrakesMax = hi;
			int toggles = dev.m_iLightsMax;
			float cool = dev.m_fLightsCooldown;
			Pair(V(v, 15), toggles, cool);
			dev.m_iLightsMax = toggles;
			dev.m_fLightsCooldown = cool;
			toggles = dev.m_iEngineMax;
			cool = dev.m_fEngineCooldown;
			Pair(V(v, 16), toggles, cool);
			dev.m_iEngineMax = toggles;
			dev.m_fEngineCooldown = cool;
			lo = dev.m_fAlarmMin;
			hi = dev.m_fAlarmMax;
			Range(V(v, 17), lo, hi);
			dev.m_fAlarmMin = lo;
			dev.m_fAlarmMax = hi;
			count++;
		}

		return Added(count, vtype, targets);
	}

	//------------------------------------------------------------------------------------------------
	//! 0 file, 1 content, 2 seconds, 3 virtual size, 4 encryption, 5 key, 6 custom id, 7 access, 8 on object
	protected static string ExecDatabase(notnull array<IEntity> ents, notnull array<string> v)
	{
		IEntity host;
		if (B(v, 8) && !ents.IsEmpty())
			host = ents[0];

		int exec = -1;
		if (ROOT_RCW_Util.IsNumber(V(v, 6)))
			exec = V(v, 6).ToInt();

		int algo = Math.Clamp(V(v, 4).ToInt(), 0, ROOT_AER_Encryption.COUNT - 1);
		ROOT_RCW_Device dev = ROOT_RCW_API.AddDatabase(host, V(v, 0), V(v, 1), N(v, 2, 10), V(v, 3), algo, V(v, 5), exec);
		if (!dev)
			return "failed.";

		ApplyAccess(dev, V(v, 7));
		dev.m_bAllowLocation = host != null;
		return string.Format("database #%1 added, identifier %2.", dev.m_iId, dev.m_sCode);
	}

	//------------------------------------------------------------------------------------------------
	//! 0 radius, 1 name, 2 time, 3 frequency, 4 last ping, 5 marker, 6 retrack, 7 hidden, 8 factions, 9 access, 10 cost
	protected static string ExecGps(notnull array<IEntity> ents, vector pos, notnull array<string> v)
	{
		array<IEntity> targets = {};
		Targets(ROOT_RCW_EType.GPS, ents, pos, N(v, 0, 0), targets);
		int count;
		foreach (IEntity ent : targets)
		{
			ROOT_RCW_Device dev = ROOT_RCW_API.AddGpsTracker(ent, V(v, 1), N(v, 2, 60), N(v, 3, 5), N(v, 4, 30), V(v, 5), B(v, 6), B(v, 7));
			if (!dev)
				continue;

			dev.m_aRecipients.Copy(ROOT_RCW_Util.List(V(v, 8)));
			Common(dev, "", V(v, 9), true, V(v, 10));
			count++;
		}

		return Added(count, ROOT_RCW_EType.GPS, targets);
	}

	//------------------------------------------------------------------------------------------------
	//! 0 radius, 1 name, 2 effect radius, 3 area, 4 A, 5 B, 6 angle, 7 rectangle, 8 overload, 9 explosion, 10 excluded, 11 access, 12 cost
	protected static string ExecGrid(notnull array<IEntity> ents, vector pos, notnull array<string> v)
	{
		array<IEntity> targets = {};
		Targets(ROOT_RCW_EType.POWERGRID, ents, pos, N(v, 0, 0), targets);
		int count;
		foreach (IEntity ent : targets)
		{
			ROOT_RCW_Device dev = ROOT_RCW_API.AddPowerGrid(ent, V(v, 1), N(v, 2, 100), B(v, 8), V(v, 9), ROOT_RCW_Util.List(V(v, 10)));
			if (!dev)
				continue;

			if (B(v, 3))
				ROOT_RCW_API.SetGridArea(dev, pos, N(v, 4, 100), N(v, 5, 100), N(v, 6, 0), B(v, 7));

			Common(dev, "", V(v, 11), true, V(v, 12));
			count++;
		}

		return Added(count, ROOT_RCW_EType.POWERGRID, targets);
	}

	//------------------------------------------------------------------------------------------------
	//! 0 radius, 1 name, 2 on effect, 3 off effect, 4 prefab, 5 access, 6 location, 7 cost
	protected static string ExecCustom(notnull array<IEntity> ents, vector pos, notnull array<string> v)
	{
		array<IEntity> targets = {};
		Targets(ROOT_RCW_EType.CUSTOM, ents, pos, N(v, 0, 0), targets);
		int count;
		foreach (IEntity ent : targets)
		{
			ROOT_RCW_Device dev = ROOT_RCW_API.AddCustomDevice(ent, V(v, 1), V(v, 2).ToInt(), V(v, 3).ToInt(), V(v, 4));
			if (!dev)
				continue;

			Common(dev, "", V(v, 5), B(v, 6), V(v, 7));
			count++;
		}

		return Added(count, ROOT_RCW_EType.CUSTOM, targets);
	}

	//------------------------------------------------------------------------------------------------
	protected static string ExecAccess(notnull array<IEntity> ents, vector pos, notnull array<string> v)
	{
		array<ROOT_RCW_Device> devs = {};
		DevicesAt(ents, pos, N(v, 0, 10), devs);
		foreach (ROOT_RCW_Device dev : devs)
		{
			ApplyAccess(dev, V(v, 1), B(v, 2));
		}

		return string.Format("access changed on %1 device(s).", devs.Count());
	}

	//------------------------------------------------------------------------------------------------
	protected static string ExecCopyLinks(notnull array<string> v)
	{
		string from = V(v, 0);
		string to = V(v, 1);
		if (from.IsEmpty() || to.IsEmpty() || from == to)
			return "choose two different laptops.";

		array<ROOT_RCW_Device> all = {};
		ROOT_RCW_Registry.Get().List(ROOT_RCW_EType.NONE, all);
		int count;
		foreach (ROOT_RCW_Device dev : all)
		{
			if (B(v, 2))
				dev.m_aLinks.RemoveItem(to);

			if (dev.m_aLinks.Contains(from) && !dev.m_aLinks.Contains(to))
			{
				dev.m_aLinks.Insert(to);
				count++;
			}
		}

		return string.Format("%1 link(s) copied.", count);
	}

	//------------------------------------------------------------------------------------------------
	protected static string ExecIdentifier(notnull array<IEntity> ents, vector pos, notnull array<string> v)
	{
		ROOT_RCW_Registry r = ROOT_RCW_Registry.Get();
		array<ROOT_RCW_Device> devs = {};
		DevicesAt(ents, pos, 10, devs);
		string code = V(v, 1).Trim();
		string fail;
		int count;
		foreach (ROOT_RCW_Device dev : devs)
		{
			if (B(v, 3))
				r.RevokeCode(dev);

			if (code.IsEmpty() && dev.m_sCode.IsEmpty())
			{
				dev.m_bCodeGrants = B(v, 2);
				count++;
				continue;
			}

			string next = dev.m_sCode;
			if (code == "*")
				next = "";
			else if (!code.IsEmpty())
				next = code;

			if (r.SetCode(dev, next, B(v, 2)))
				count++;
			else
				fail = " Code taken.";
		}

		return string.Format("%1 device(s) updated.%2", count, fail);
	}

	//------------------------------------------------------------------------------------------------
	protected static string ExecHidden(notnull array<string> v)
	{
		int count;
		foreach (string id : ROOT_RCW_Util.List(V(v, 1)))
		{
			ROOT_RCW_Device dev = ROOT_RCW_Registry.Get().Find(ROOT_RCW_EType.GPS, id.ToInt());
			if (dev && dev.m_bHidden)
			{
				dev.m_bHidden = false;
				count++;
			}
		}

		return string.Format("%1 tracker(s) unhidden.", count);
	}

	//------------------------------------------------------------------------------------------------
	protected static string ExecRemove(notnull array<IEntity> ents, vector pos, notnull array<string> v)
	{
		array<ROOT_RCW_Device> devs = {};
		DevicesAt(ents, pos, N(v, 0, 10), devs);
		int only = V(v, 1).ToInt();
		int count;
		foreach (ROOT_RCW_Device dev : devs)
		{
			if (only == 0 || dev.m_iType == only)
			{
				ROOT_RCW_Registry.Get().Remove(dev);
				count++;
			}
		}

		return string.Format("%1 device(s) removed.", count);
	}

	//------------------------------------------------------------------------------------------------
	//------------------------------------------------------------------------------------------------
	//! Setting keys of the costs form (keys ending in _cost) or the settings form (the others).
	protected static void SettingKeys(string form, notnull array<string> keys)
	{
		array<string> all = {};
		ROOT_RCW_Settings.NumberKeys(all);
		foreach (string k : all)
		{
			if (k.EndsWith("_cost") == (form == "rcw_costs"))
				keys.Insert(k);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static string ExecCosts(string form, notnull array<string> v)
	{
		array<string> keys = {};
		SettingKeys(form, keys);
		ROOT_RCW_Settings settings = ROOT_RCW_SettingsManager.Get();
		int count;
		foreach (int i, string k : keys)
		{
			if (ROOT_RCW_Util.IsNumber(V(v, i)) && settings.SetNumber(k, V(v, i).ToFloat()))
				count++;
		}

		ROOT_RCW_SettingsManager.Broadcast();
		return string.Format("%1 value(s) applied.", count);
	}

	//------------------------------------------------------------------------------------------------
	protected static string ExecCipher(notnull array<string> v)
	{
		int algo = Math.Clamp(V(v, 1).ToInt(), 1, ROOT_AER_Encryption.COUNT - 1);
		string key = V(v, 2);
		if (key.IsEmpty())
			key = ROOT_AER_Encryption.DefaultKey(algo);

		string err = ROOT_AER_Encryption.CheckKey(algo, key);
		if (!err.IsEmpty())
			return err;

		return "result: " + ROOT_AER_Encryption.Apply(algo, V(v, 3), key, V(v, 0) == "decrypt");
	}

	//------------------------------------------------------------------------------------------------
	protected static string Added(int count, int type, notnull array<IEntity> targets)
	{
		if (targets.IsEmpty())
			return "no matching object selected or near the cursor.";

		return string.Format("%1 %2 registered.", count, ROOT_RCW_Type.Label(type));
	}
}
