//! Building doors: door N = Nth BaseDoorComponent of the building and its children. Open / close move the door
//! (server, replicated by the door); locks block the door action on every machine (lock list sent to all).
class ROOT_RCW_Doors
{
	protected static ref set<string> s_aLocked = new set<string>();	//!< Door entity refs, all machines
	protected static ref map<IEntity, string> s_mRefs = new map<IEntity, string>();	//!< Door entity -> ref (doors do not move)

	//------------------------------------------------------------------------------------------------
	static void Find(IEntity building, notnull array<BaseDoorComponent> doors, array<IEntity> owners = null)
	{
		if (!building)
			return;

		BaseDoorComponent own = BaseDoorComponent.Cast(building.FindComponent(BaseDoorComponent));
		if (own)
		{
			doors.Insert(own);
			if (owners)
				owners.Insert(building);
		}

		IEntity child = building.GetChildren();
		while (child)
		{
			Find(child, doors, owners);
			child = child.GetSibling();
		}
	}

	//------------------------------------------------------------------------------------------------
	static int Count(IEntity building)
	{
		array<BaseDoorComponent> doors = {};
		Find(building, doors);
		return doors.Count();
	}

	//------------------------------------------------------------------------------------------------
	static bool IsOpen(BaseDoorComponent door)
	{
		return door && Math.AbsFloat(door.GetControlValue()) >= 0.5;
	}

	//------------------------------------------------------------------------------------------------
	//! Door entity (owner of the door component) locked.
	static bool IsLocked(IEntity doorEntity)
	{
		if (!doorEntity || s_aLocked.IsEmpty())
			return false;

		string eref;
		if (!s_mRefs.Find(doorEntity, eref))
		{
			eref = ROOT_RCW_Ref.Of(doorEntity);
			s_mRefs.Set(doorEntity, eref);
		}

		return s_aLocked.Contains(eref);
	}

	//------------------------------------------------------------------------------------------------
	//! Server. door 0 = all. Returns the door numbers that change (dryRun: nothing is changed).
	static void SetState(ROOT_RCW_Device d, int door, int state, bool dryRun, notnull array<int> changed)
	{
		array<BaseDoorComponent> doors = {};
		array<IEntity> owners = {};
		Find(d.m_Entity, doors, owners);
		foreach (int i, BaseDoorComponent c : doors)
		{
			int n = i + 1;
			if (door > 0 && n != door)
				continue;

			bool open = IsOpen(c);
			bool locked = IsLocked(owners[i]);
			bool wantOpen = open;
			bool wantLock = locked;
			switch (state)
			{
				case ROOT_RCW_EDoorState.OPEN: wantOpen = true; break;
				case ROOT_RCW_EDoorState.CLOSED: wantOpen = false; break;
				case ROOT_RCW_EDoorState.LOCKED: wantLock = true; break;
				case ROOT_RCW_EDoorState.UNLOCKED: wantLock = false; break;
				case ROOT_RCW_EDoorState.LOCKOPEN: wantOpen = true; wantLock = true; break;
				case ROOT_RCW_EDoorState.LOCKCLOSED: wantOpen = false; wantLock = true; break;
			}

			if (wantOpen == open && wantLock == locked)
				continue;

			changed.Insert(n);
			if (dryRun)
				continue;

			if (wantOpen != open)
			{
				float v = 0;
				if (wantOpen)
					v = 1;

				c.SetControlValue(v, RplId.Invalid());
			}

			if (wantLock != locked)
				SetLock(owners[i], wantLock);
		}

		if (!dryRun && !changed.IsEmpty())
			ROOT_RCW_API.InvokeDoorChanged(d, door, state);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: lock flag of one door entity, sent to every player.
	protected static void SetLock(IEntity doorEntity, bool locked)
	{
		string eref = ROOT_RCW_Ref.Of(doorEntity);
		if (locked)
			s_aLocked.Insert(eref);
		else
			s_aLocked.RemoveItem(eref);

		array<string> f = {eref, ROOT_AER_Util.BoolStr(locked)};
		ROOT_RCW_Net.SendToAll(ROOT_RCW_EOp.DOOR_LOCK, ROOT_AER_Codec.Join(f));
	}

	//------------------------------------------------------------------------------------------------
	//! Server: door rows "n open locked" of a building.
	static string Status(ROOT_RCW_Device d)
	{
		array<BaseDoorComponent> doors = {};
		array<IEntity> owners = {};
		Find(d.m_Entity, doors, owners);
		int open, locked;
		foreach (int i, BaseDoorComponent c : doors)
		{
			if (IsOpen(c))
				open++;

			if (IsLocked(owners[i]))
				locked++;
		}

		return string.Format("%1 doors, %2 open, %3 locked", doors.Count(), open, locked);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: drops the locks of a removed building.
	static void Forget(ROOT_RCW_Device d)
	{
		if (!d || d.m_iType != ROOT_RCW_EType.DOOR || !d.m_Entity)
			return;

		array<BaseDoorComponent> doors = {};
		array<IEntity> owners = {};
		Find(d.m_Entity, doors, owners);
		foreach (IEntity o : owners)
		{
			if (IsLocked(o))
				SetLock(o, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Server: every lock to a joining player.
	static void SendState(int playerId)
	{
		foreach (string eref : s_aLocked)
		{
			array<string> f = {eref, "1"};
			ROOT_RCW_Net.SendToPlayer(playerId, ROOT_RCW_EOp.DOOR_LOCK, ROOT_AER_Codec.Join(f));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Client: ref, locked.
	static void ApplyClient(array<string> f)
	{
		if (f.Count() < 2 || Replication.IsServer())
			return;

		if (f[1] == "1")
			s_aLocked.Insert(f[0]);
		else
			s_aLocked.RemoveItem(f[0]);
	}

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		s_aLocked.Clear();
		s_mRefs.Clear();
	}
}

//! Locked doors cannot be opened or closed by hand.
modded class SCR_DoorUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (ROOT_RCW_Doors.IsLocked(GetOwner()))
		{
			SetCannotPerformReason("Locked");
			return false;
		}

		return super.CanBePerformedScript(user);
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (ROOT_RCW_Doors.IsLocked(pOwnerEntity))
			return;

		super.PerformAction(pOwnerEntity, pUserEntity);
	}
}
