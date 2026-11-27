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
		if (!e)
			return 0;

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
		if (!e)
			return "Error: vehicle gone.";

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
		if (!e)
			return "Error: object gone.";

		DamageManagerComponent dm = DamageManagerComponent.Cast(e.FindComponent(DamageManagerComponent));
		if (!dm)
			return "Error: object cannot be destroyed.";

		dm.SetHealthScaled(0);
		return "";
	}

	static const int FX_SPEED = 0;
	static const int FX_BRAKE = 1;

	//------------------------------------------------------------------------------------------------
	//! Server: physics effect on the machine that simulates the vehicle (its replication owner, for example
	//! the driver's client); sent to every player, the owner applies it.
	protected static string SendFx(IEntity e, int kind, float value)
	{
		if (!e.GetPhysics())
			return "Error: vehicle has no physics.";

		RplComponent rpl = RplComponent.Cast(e.FindComponent(RplComponent));
		if (!rpl || rpl.IsOwner())
		{
			ApplyFx(e, kind, value);
			return "";
		}

		RplId id = Replication.FindItemId(rpl);
		array<int> players = {};
		GetGame().GetPlayerManager().GetPlayers(players);
		foreach (int p : players)
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(p));
			if (pc)
				pc.ROOT_RCW_VehicleFx(id, kind, value);
		}

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Owner of the vehicle: applies a physics effect.
	static void ApplyFx(IEntity e, int kind, float value)
	{
		if (!e || !e.GetPhysics())
			return;

		if (kind == FX_SPEED)
		{
			Physics phys = e.GetPhysics();
			phys.SetVelocity(phys.GetVelocity() + e.GetTransformAxis(2) * (value / 3.6));
			return;
		}

		BrakeStep(e, value, 50);
	}

	//------------------------------------------------------------------------------------------------
	//! Client: effect for a vehicle this machine owns.
	static void OnFx(RplId id, int kind, float value)
	{
		RplComponent rpl = RplComponent.Cast(Replication.FindItem(id));
		if (rpl && rpl.IsOwner())
			ApplyFx(rpl.GetEntity(), kind, value);
	}

	//------------------------------------------------------------------------------------------------
	//! Adds kmh along the vehicle's forward axis.
	static string AddSpeed(IEntity e, float kmh)
	{
		if (!e)
			return "Error: vehicle gone.";

		return SendFx(e, FX_SPEED, kmh);
	}

	//------------------------------------------------------------------------------------------------
	//! Emergency brake: removes decel m/s per second until stopped (5 s at most). Land vehicles only.
	static string Brake(IEntity e, float decel)
	{
		if (!e)
			return "Error: vehicle gone.";

		if (!e.FindComponent(CarControllerComponent) && !e.FindComponent(TrackedControllerComponent))
			return "Error: brakes work on land vehicles only.";

		return SendFx(e, FX_BRAKE, decel);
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
		if (!e)
			return "Error: vehicle gone.";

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
		if (!e)
			return false;

		BaseVehicleControllerComponent vc = BaseVehicleControllerComponent.Cast(e.FindComponent(BaseVehicleControllerComponent));
		return vc && vc.IsEngineOn();
	}

	//------------------------------------------------------------------------------------------------
	//! Hazard lights and horn for the given seconds.
	static string Alarm(IEntity e, float seconds)
	{
		if (!e)
			return "Error: vehicle gone.";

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
		if (!e)
			return "Error: drone gone.";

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
		if (!e)
			return "none";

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
