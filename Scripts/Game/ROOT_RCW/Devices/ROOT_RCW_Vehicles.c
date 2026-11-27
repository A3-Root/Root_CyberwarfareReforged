//! Server: vehicle and drone effects. Every call returns an empty string on success, else the error text.
class ROOT_RCW_Vehicles
{
	//------------------------------------------------------------------------------------------------
	static bool IsVehicle(IEntity e)
	{
		return e && e.FindComponent(BaseVehicleControllerComponent) != null;
	}

	//------------------------------------------------------------------------------------------------
	//! Fuel in percent of all tanks.
	static float GetFuel(IEntity e)
	{
		array<SCR_FuelManagerComponent> managers = {};
		SCR_FuelManagerComponent.GetAllFuelManagers(e, managers);
		float fuel, maxFuel, pct;
		SCR_FuelManagerComponent.GetTotalValuesOfFuelNodesOfFuelManagers(managers, fuel, maxFuel, pct);
		if (maxFuel <= 0)
			return 0;

		return fuel / maxFuel * 100;
	}

	//------------------------------------------------------------------------------------------------
	//! Sets every tank to pct (0-100). Above 100 destroys the vehicle.
	static string SetFuel(IEntity e, float pct)
	{
		if (pct > 100)
			return Destroy(e);

		array<SCR_FuelManagerComponent> managers = {};
		SCR_FuelManagerComponent.GetAllFuelManagers(e, managers);
		int n;
		foreach (SCR_FuelManagerComponent m : managers)
		{
			array<SCR_FuelNode> nodes = {};
			m.GetScriptedFuelNodesList(nodes);
			foreach (SCR_FuelNode node : nodes)
			{
				node.SetFuel(node.GetMaxFuel() * Math.Clamp(pct, 0, 100) / 100);
				n++;
			}
		}

		if (n == 0)
			return "Error: vehicle has no fuel tank.";

		return "";
	}

	//------------------------------------------------------------------------------------------------
	static string Destroy(IEntity e)
	{
		DamageManagerComponent dm = DamageManagerComponent.Cast(e.FindComponent(DamageManagerComponent));
		if (!dm)
			return "Error: object cannot be destroyed.";

		dm.SetHealthScaled(0);
		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Adds kmh along the vehicle's forward axis.
	static string AddSpeed(IEntity e, float kmh)
	{
		Physics phys = e.GetPhysics();
		if (!phys)
			return "Error: vehicle has no physics.";

		vector fwd = e.GetTransformAxis(2);
		phys.SetVelocity(phys.GetVelocity() + fwd * (kmh / 3.6));
		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Emergency brake: removes decel m/s per second until stopped (5 s at most). Land vehicles only.
	static string Brake(IEntity e, float decel)
	{
		if (!e.FindComponent(CarControllerComponent) && !e.FindComponent(TrackedControllerComponent))
			return "Error: brakes work on land vehicles only.";

		if (!e.GetPhysics())
			return "Error: vehicle has no physics.";

		BrakeStep(e, decel, 50);
		return "";
	}

	//------------------------------------------------------------------------------------------------
	protected static void BrakeStep(IEntity e, float decel, int steps)
	{
		if (!e || !e.GetPhysics() || steps <= 0)
			return;

		Physics phys = e.GetPhysics();
		vector v = phys.GetVelocity();
		float speed = v.Length();
		float cut = decel * 0.1;
		if (speed <= cut)
		{
			phys.SetVelocity(vector.Zero);
			return;
		}

		phys.SetVelocity(v * ((speed - cut) / speed));
		GetGame().GetCallqueue().CallLater(BrakeStep, 100, false, e, decel, steps - 1);
	}

	//------------------------------------------------------------------------------------------------
	static string Engine(IEntity e, bool on)
	{
		BaseVehicleControllerComponent vc = BaseVehicleControllerComponent.Cast(e.FindComponent(BaseVehicleControllerComponent));
		if (!vc)
			return "Error: object has no engine.";

		if (on)
			vc.ForceStartEngine();
		else
			vc.ForceStopEngine();

		return "";
	}

	//------------------------------------------------------------------------------------------------
	static bool EngineOn(IEntity e)
	{
		BaseVehicleControllerComponent vc = BaseVehicleControllerComponent.Cast(e.FindComponent(BaseVehicleControllerComponent));
		return vc && vc.IsEngineOn();
	}

	//------------------------------------------------------------------------------------------------
	//! Hazard lights and horn for the given seconds.
	static string Alarm(IEntity e, float seconds)
	{
		BaseLightManagerComponent m = BaseLightManagerComponent.Cast(e.FindComponent(BaseLightManagerComponent));
		if (m)
			m.SetLightsState(ELightType.Hazard, true);

		AlarmBeep(e, Math.Max(Math.Round(seconds * 2), 1));
		return "";
	}

	//------------------------------------------------------------------------------------------------
	protected static void AlarmBeep(IEntity e, int beeps)
	{
		if (!e)
			return;

		if (beeps <= 0)
		{
			BaseLightManagerComponent m = BaseLightManagerComponent.Cast(e.FindComponent(BaseLightManagerComponent));
			if (m)
				m.SetLightsState(ELightType.Hazard, false);

			return;
		}

		ROOT_AER_DeviceComponent d = ROOT_AER_DeviceComponent.Of(e);
		if (d)
			d.BroadcastSound(ROOT_AER_Sound.ERROR);
		else
			ROOT_RCW_Sound.Broadcast(e);

		GetGame().GetCallqueue().CallLater(AlarmBeep, 500, false, e, beeps - 1);
	}

	//------------------------------------------------------------------------------------------------
	//! Faction key from a side name: west, east, guer, civ (or a faction key).
	static string FactionKey(string side)
	{
		switch (ROOT_AER_Util.Lower(side))
		{
			case "west":
			case "blufor": return "US";
			case "east":
			case "opfor": return "USSR";
			case "guer":
			case "ind":
			case "independent": return "FIA";
			case "civ":
			case "civilian": return "CIV";
		}

		return side;
	}

	//------------------------------------------------------------------------------------------------
	//! Moves the vehicle and its crew to a faction.
	static string SetFaction(IEntity e, string side)
	{
		FactionManager fm = GetGame().GetFactionManager();
		if (!fm)
			return "Error: no factions in this mission.";

		Faction f = fm.GetFactionByKey(FactionKey(side));
		if (!f)
			return "Error: unknown faction '" + side + "'.";

		SCR_FactionAffiliationComponent.SetFaction(e, f);
		BaseCompartmentManagerComponent cm = BaseCompartmentManagerComponent.Cast(e.FindComponent(BaseCompartmentManagerComponent));
		if (cm)
		{
			array<BaseCompartmentSlot> slots = {};
			cm.GetCompartments(slots);
			foreach (BaseCompartmentSlot slot : slots)
			{
				IEntity c = slot.GetOccupant();
				if (c)
					SCR_FactionAffiliationComponent.SetFaction(c, f);
			}
		}

		return "";
	}

	//------------------------------------------------------------------------------------------------
	static string GetFactionKey(IEntity e)
	{
		FactionAffiliationComponent fa = FactionAffiliationComponent.Cast(e.FindComponent(FactionAffiliationComponent));
		if (!fa || !fa.GetAffiliatedFaction())
			return "none";

		return fa.GetAffiliatedFaction().GetFactionKey();
	}
}

//! Alarm sound for objects without an AER device component: AER error tone at the object for nearby players.
class ROOT_RCW_Sound
{
	//------------------------------------------------------------------------------------------------
	static void Broadcast(IEntity e)
	{
		array<int> players = {};
		GetGame().GetPlayerManager().GetPlayers(players);
		foreach (int p : players)
		{
			IEntity pe = GetGame().GetPlayerManager().GetPlayerControlledEntity(p);
			if (pe && vector.Distance(pe.GetOrigin(), e.GetOrigin()) < 60)
				ROOT_RCW_Net.SendToPlayer(p, ROOT_RCW_EOp.SOUND, "");
		}
	}
}
