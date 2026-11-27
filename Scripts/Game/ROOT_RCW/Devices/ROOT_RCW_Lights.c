//! Lights: interactive lights (lamps, street lights), vehicle lights, AER lamps and plain light entities.
//! The server decides; every machine applies the state (sent to all and to joining players).
class ROOT_RCW_Lights
{
	protected static ref map<string, bool> s_mState = new map<string, bool>();	//!< Server: ref -> on

	//------------------------------------------------------------------------------------------------
	//! Entity controls at least one light.
	static bool IsLight(IEntity e)
	{
		if (!e)
			return false;

		if (e.FindComponent(SCR_BaseInteractiveLightComponent) || e.FindComponent(BaseLightManagerComponent))
			return true;

		if (e.FindComponent(ROOT_AER_LampComponent))
			return true;

		IEntity child = e.GetChildren();
		while (child)
		{
			if (LightEntity.Cast(child))
				return true;

			child = child.GetSibling();
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsOn(IEntity e)
	{
		if (!e)
			return false;

		SCR_BaseInteractiveLightComponent l = SCR_BaseInteractiveLightComponent.Cast(e.FindComponent(SCR_BaseInteractiveLightComponent));
		if (l)
			return l.IsOn();

		BaseLightManagerComponent m = BaseLightManagerComponent.Cast(e.FindComponent(BaseLightManagerComponent));
		if (m)
			return m.GetLightsState(ELightType.Head);

		if (e.FindComponent(ROOT_AER_LampComponent))
			return ROOT_AER_API.GetPowerState(e) == ROOT_AER_EPowerState.ON;

		bool on;
		if (s_mState.Find(ROOT_RCW_Ref.Of(e), on))
			return on;

		IEntity child = e.GetChildren();
		while (child)
		{
			LightEntity le = LightEntity.Cast(child);
			if (le)
				return le.IsEnabled();

			child = child.GetSibling();
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: switches an entity's lights for everyone.
	static void Set(IEntity e, bool on)
	{
		if (!e)
			return;

		if (e.FindComponent(ROOT_AER_LampComponent))
		{
			int state = ROOT_AER_EPowerState.OFF;
			if (on)
				state = ROOT_AER_EPowerState.ON;

			ROOT_AER_API.SetPowerState(e, state);
			return;
		}

		string eref = ROOT_RCW_Ref.Of(e);
		s_mState.Set(eref, on);
		Apply(e, on);
		array<string> f = {eref, ROOT_AER_Util.BoolStr(on)};
		ROOT_RCW_Net.SendToAll(ROOT_RCW_EOp.LIGHT, ROOT_AER_Codec.Join(f));
	}

	//------------------------------------------------------------------------------------------------
	//! Local effect on this machine.
	protected static void Apply(IEntity e, bool on)
	{
		SCR_BaseInteractiveLightComponent l = SCR_BaseInteractiveLightComponent.Cast(e.FindComponent(SCR_BaseInteractiveLightComponent));
		if (l)
			l.ToggleLight(on, true, false);

		BaseLightManagerComponent m = BaseLightManagerComponent.Cast(e.FindComponent(BaseLightManagerComponent));
		if (m && Replication.IsServer())
		{
			m.SetLightsState(ELightType.Head, on);
			m.SetLightsState(ELightType.Rear, on);
			m.SetLightsState(ELightType.Presence, on);
		}

		IEntity child = e.GetChildren();
		while (child)
		{
			LightEntity le = LightEntity.Cast(child);
			if (le && !l)
				le.SetEnabled(on);

			child = child.GetSibling();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Server: lights in a sphere, skipping excluded prefabs.
	static void InArea(vector center, float radius, notnull array<string> excluded, notnull array<IEntity> result)
	{
		s_aQuery = result;
		s_aExcluded = excluded;
		GetGame().GetWorld().QueryEntitiesBySphere(center, radius, Collect, null, EQueryEntitiesFlags.ALL);
		s_aQuery = null;
		s_aExcluded = null;
	}

	protected static array<IEntity> s_aQuery;
	protected static array<string> s_aExcluded;

	//------------------------------------------------------------------------------------------------
	protected static bool Collect(IEntity e)
	{
		if (!IsLight(e) || s_aQuery.Contains(e))
			return true;

		string prefab = ROOT_RCW_Ref.Prefab(e);
		foreach (string x : s_aExcluded)
		{
			if (!x.IsEmpty() && prefab.Contains(x))
				return true;
		}

		if (e.FindComponent(BaseLightManagerComponent) && e.FindComponent(BaseVehicleControllerComponent))
			return true;

		s_aQuery.Insert(e);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: every switched light to a joining player.
	static void SendState(int playerId)
	{
		foreach (string eref, bool on : s_mState)
		{
			array<string> f = {eref, ROOT_AER_Util.BoolStr(on)};
			ROOT_RCW_Net.SendToPlayer(playerId, ROOT_RCW_EOp.LIGHT, ROOT_AER_Codec.Join(f));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Client: ref, on.
	static void ApplyClient(array<string> f)
	{
		if (f.Count() < 2 || Replication.IsServer())
			return;

		IEntity e = ROOT_RCW_Ref.Resolve(f[0]);
		if (e)
		{
			Apply(e, f[1] == "1");
			s_mPending.Remove(f[0]);
			return;
		}

		s_mPending.Set(f[0], f[1] == "1");
		if (!s_bRetrying)
		{
			s_bRetrying = true;
			GetGame().GetCallqueue().CallLater(Retry, 5000, true);
		}
	}

	protected static ref map<string, bool> s_mPending = new map<string, bool>();	//!< Client: states of lights not streamed in yet
	protected static bool s_bRetrying;

	//------------------------------------------------------------------------------------------------
	//! Client, every 5 s while states are pending: applies them once their object exists here.
	protected static void Retry()
	{
		array<string> done = {};
		foreach (string pendingRef, bool on : s_mPending)
		{
			IEntity e = ROOT_RCW_Ref.Resolve(pendingRef);
			if (!e)
				continue;

			Apply(e, on);
			done.Insert(pendingRef);
		}

		foreach (string doneRef : done)
		{
			s_mPending.Remove(doneRef);
		}

		if (s_mPending.IsEmpty())
		{
			GetGame().GetCallqueue().Remove(Retry);
			s_bRetrying = false;
		}
	}

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		s_mState.Clear();
		s_mPending.Clear();
		GetGame().GetCallqueue().Remove(Retry);
		s_bRetrying = false;
	}
}
