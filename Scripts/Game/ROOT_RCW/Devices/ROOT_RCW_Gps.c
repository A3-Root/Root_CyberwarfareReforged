//! Server: GPS tracking runs. A run sends the tracker position every m_fTrackFrequency s for m_fTrackTime s to the
//! operator and to players of m_aRecipients factions; afterwards the last ping marker stays m_fLastPing s.
//! Statuses: Untracked, Tracking, Completed, Untrackable, Dead.
class ROOT_RCW_Gps
{
	protected static ref map<string, int> s_mOperators = new map<string, int>();	//!< Device key -> operator player

	//------------------------------------------------------------------------------------------------
	static bool CanStart(ROOT_RCW_Device d, out string reason)
	{
		if (d.m_sStatus == "Tracking")
		{
			reason = "Error: tracker is already being tracked.";
			return false;
		}

		if (d.m_sStatus == "Completed" && !d.m_bRetrack)
		{
			reason = "Error: tracker cannot be tracked again.";
			return false;
		}

		if (!d.m_Entity)
		{
			d.m_sStatus = "Untrackable";
			reason = "Error: tracker is not responding.";
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	static string Start(ROOT_RCW_Device d, int playerId)
	{
		d.m_sStatus = "Tracking";
		s_mOperators.Set(d.Key(), playerId);
		int pings = Math.Max(Math.Ceil(d.m_fTrackTime / Math.Max(d.m_fTrackFrequency, 1)), 1);
		Ping(d.Key(), pings);
		ROOT_RCW_API.InvokeTracker(d, d.Pos(), true);
		return string.Format("Tracking GPS #%1 (%2): every %3 s for %4 s. Open the map.", d.m_iId, d.m_sName, d.m_fTrackFrequency, d.m_fTrackTime);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Ping(string key, int left)
	{
		ROOT_RCW_Device d = ROOT_RCW_Registry.Get().FindKey(key);
		if (!d)
			return;

		bool alive = d.m_Entity != null;
		vector p = d.Pos();
		if (!alive || left <= 0)
		{
			if (alive)
				d.m_sStatus = "Completed";
			else
				d.m_sStatus = "Dead";

			Send(d, p, false);
			GetGame().GetCallqueue().CallLater(Clear, Math.Max(d.m_fLastPing, 1) * 1000, false, key);
			ROOT_RCW_API.InvokeTracker(d, p, false);
			return;
		}

		Send(d, p, true);
		GetGame().GetCallqueue().CallLater(Ping, Math.Max(d.m_fTrackFrequency, 1) * 1000, false, key, left - 1);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Send(ROOT_RCW_Device d, vector p, bool active)
	{
		ROOT_RCW_Settings s = ROOT_RCW_SettingsManager.Get();
		string text = d.m_sMarker;
		if (text.IsEmpty())
			text = d.m_sName;

		int colour = s.m_iGpsColorActive;
		if (!active)
		{
			text += " (last ping)";
			colour = s.m_iGpsColorLastPing;
		}

		array<string> f = {"gps" + d.m_iId.ToString(), p[0].ToString(), p[2].ToString(), text, colour.ToString(), ROOT_AER_Util.BoolStr(active)};
		string data = ROOT_AER_Codec.Join(f);
		array<int> players = {};
		Recipients(d, players);
		foreach (int pid : players)
		{
			ROOT_RCW_Net.SendToPlayer(pid, ROOT_RCW_EOp.GPS_MARKER, data);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void Clear(string key)
	{
		ROOT_RCW_Device d = ROOT_RCW_Registry.Get().FindKey(key);
		if (!d || d.m_sStatus == "Tracking")
			return;

		array<int> players = {};
		Recipients(d, players);
		foreach (int pid : players)
		{
			ROOT_RCW_Net.SendToPlayer(pid, ROOT_RCW_EOp.GPS_REMOVE, "gps" + d.m_iId.ToString());
		}

		s_mOperators.Remove(key);
	}

	//------------------------------------------------------------------------------------------------
	//! Removed tracker: clears its markers on the recipients.
	static void Forget(ROOT_RCW_Device d)
	{
		if (!d || d.m_iType != ROOT_RCW_EType.GPS)
			return;

		array<int> players = {};
		Recipients(d, players);
		foreach (int pid : players)
		{
			ROOT_RCW_Net.SendToPlayer(pid, ROOT_RCW_EOp.GPS_REMOVE, "gps" + d.m_iId.ToString());
		}

		s_mOperators.Remove(d.Key());
	}

	//------------------------------------------------------------------------------------------------
	//! Operator plus every player of a recipient faction.
	protected static void Recipients(ROOT_RCW_Device d, notnull array<int> players)
	{
		int op;
		if (s_mOperators.Find(d.Key(), op) && op > 0)
			players.Insert(op);

		if (!Replication.IsRunning() && players.IsEmpty())
			players.Insert(SCR_PlayerController.GetLocalPlayerId());

		if (d.m_aRecipients.IsEmpty())
			return;

		array<int> all = {};
		GetGame().GetPlayerManager().GetPlayers(all);
		SCR_FactionManager fm = SCR_FactionManager.Cast(GetGame().GetFactionManager());
		foreach (int p : all)
		{
			if (players.Contains(p) || !fm)
				continue;

			Faction f = fm.GetPlayerFaction(p);
			if (f && d.m_aRecipients.Contains(f.GetFactionKey()))
				players.Insert(p);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Client request from a tracker item: [item ref, "attach" | "sweep"].
	static void OnItemAction(int playerId, array<string> f)
	{
		if (f.Count() < 2)
			return;

		IEntity player = GetGame().GetPlayerManager().GetPlayerControlledEntity(playerId);
		if (!player)
			return;

		IEntity item = ROOT_RCW_TrackerItemComponent.FindCarried(player);
		if (f[1] == "attach")
			Attach(playerId, player, item);
		else
			Sweep(playerId, player, item != null);
	}

	//------------------------------------------------------------------------------------------------
	//! Attaches a carried tracker to the nearest vehicle or other character within 4 m.
	protected static void Attach(int playerId, IEntity player, IEntity item)
	{
		if (!item)
		{
			ROOT_RCW_Net.Notify(playerId, "You carry no GPS tracker.");
			return;
		}

		string white = ROOT_RCW_SettingsManager.Get().m_sGpsAttachWhitelist;
		if (!white.IsEmpty())
		{
			SCR_FactionManager fm = SCR_FactionManager.Cast(GetGame().GetFactionManager());
			Faction pf;
			if (fm)
				pf = fm.GetPlayerFaction(playerId);

			if (!pf || !ROOT_RCW_Util.List(white).Contains(pf.GetFactionKey()))
			{
				ROOT_RCW_Net.Notify(playerId, "Your faction cannot plant trackers.");
				return;
			}
		}

		IEntity target = Nearest(player, 4);
		if (!target)
		{
			ROOT_RCW_Net.Notify(playerId, "No vehicle or person within 4 m.");
			return;
		}

		ROOT_RCW_TrackerItemComponent t = ROOT_RCW_TrackerItemComponent.Of(item);
		ROOT_RCW_Device d = ROOT_RCW_API.AddGpsTracker(target, t.m_sTrackerName, t.m_fTrackTime, t.m_fFrequency, t.m_fLastPing, "", true, false);
		RplComponent.DeleteRplEntity(item, false);
		if (!d)
		{
			ROOT_RCW_Net.Notify(playerId, "Tracker failed.");
			return;
		}

		ROOT_RCW_Registry.Get().SetPublic(d, true);
		ROOT_RCW_Net.Notify(playerId, string.Format("Tracker planted on %1. ID %2, identifier %3.", d.m_sName, d.m_iId, d.m_sCode));
	}

	//------------------------------------------------------------------------------------------------
	//! Searches nearby vehicles and characters for trackers; each has the setting chance to be found and removed.
	protected static void Sweep(int playerId, IEntity player, bool tool)
	{
		ROOT_RCW_Settings s = ROOT_RCW_SettingsManager.Get();
		float chance = s.m_fGpsSearchChanceNormal;
		if (tool)
			chance = s.m_fGpsSearchChanceTool;

		array<ROOT_RCW_Device> all = {};
		ROOT_RCW_Registry.Get().List(ROOT_RCW_EType.GPS, all);
		int found;
		foreach (ROOT_RCW_Device d : all)
		{
			if (!d.m_Entity || vector.Distance(d.m_Entity.GetOrigin(), player.GetOrigin()) > 6)
				continue;

			if (Math.RandomFloat01() > chance)
				continue;

			found++;
			d.m_Entity = null;
			d.m_sStatus = "Dead";
		}

		if (found == 0)
			ROOT_RCW_Net.Notify(playerId, "No GPS tracker found.");
		else
			ROOT_RCW_Net.Notify(playerId, string.Format("%1 GPS tracker(s) found and removed.", found));
	}

	protected static IEntity s_Best;
	protected static float s_fBest;
	protected static IEntity s_Self;

	//------------------------------------------------------------------------------------------------
	protected static IEntity Nearest(IEntity player, float range)
	{
		s_Best = null;
		s_fBest = range;
		s_Self = player;
		GetGame().GetWorld().QueryEntitiesBySphere(player.GetOrigin(), range, Check, null, EQueryEntitiesFlags.DYNAMIC);
		return s_Best;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Check(IEntity e)
	{
		if (e == s_Self || (!ChimeraCharacter.Cast(e) && !ROOT_RCW_Vehicles.IsVehicle(e)))
			return true;

		float d = vector.Distance(e.GetOrigin(), s_Self.GetOrigin());
		if (d < s_fBest)
		{
			s_fBest = d;
			s_Best = e;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		s_mOperators.Clear();
	}
}

//! Client: GPS markers on the map (local static markers).
class ROOT_RCW_Markers
{
	protected static ref map<string, ref SCR_MapMarkerBase> s_mMarkers = new map<string, ref SCR_MapMarkerBase>();
	protected static ref map<string, vector> s_mPos = new map<string, vector>();
	protected static ref map<string, string> s_mText = new map<string, string>();

	//------------------------------------------------------------------------------------------------
	//! id, x, z, text, colour, active
	static void Set(array<string> f)
	{
		if (f.Count() < 6)
			return;

		array<string> old = {f[0], "keep"};
		Remove(old);
		vector p = Vector(f[1].ToFloat(), 0, f[2].ToFloat());
		s_mPos.Set(f[0], p);
		s_mText.Set(f[0], f[3]);
		SCR_MapMarkerManagerComponent mm = SCR_MapMarkerManagerComponent.GetInstance();
		if (!mm)
			return;

		SCR_MapMarkerBase m = new SCR_MapMarkerBase();
		m.SetType(SCR_EMapMarkerType.PLACED_CUSTOM);
		m.SetColorEntry(f[4].ToInt());
		m.SetIconEntry(0);
		m.SetCustomText(f[3]);
		m.SetWorldPos(p[0], p[2]);
		mm.InsertStaticMarker(m, true);
		s_mMarkers.Set(f[0], m);
	}

	//------------------------------------------------------------------------------------------------
	static void Remove(array<string> f)
	{
		if (f.IsEmpty())
			return;

		SCR_MapMarkerBase m = s_mMarkers.Get(f[0]);
		SCR_MapMarkerManagerComponent mm = SCR_MapMarkerManagerComponent.GetInstance();
		if (m && mm)
			mm.RemoveStaticMarker(m);

		s_mMarkers.Remove(f[0]);
		if (f.Count() == 1)
		{
			s_mPos.Remove(f[0]);
			s_mText.Remove(f[0]);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Current markers for the desktop GPS map: id, x, z, text.
	static void Get(notnull array<string> ids, notnull array<vector> pos, notnull array<string> texts)
	{
		foreach (string id, vector p : s_mPos)
		{
			ids.Insert(id);
			pos.Insert(p);
			texts.Insert(s_mText.Get(id));
		}
	}

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		s_mMarkers.Clear();
		s_mPos.Clear();
		s_mText.Clear();
	}
}
