//! Game Master context action "Cyber Warfare...": works on the hovered / selected entities and the cursor position
//! (terrain buildings and lamps are picked by radius around the cursor). Runs on the Game Master's machine.
[BaseContainerProps(), SCR_BaseContainerCustomTitleUIInfo("m_Info")]
class ROOT_RCW_GmContextAction : SCR_BaseContextAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShown(SCR_EditableEntityComponent hoveredEntity, notnull set<SCR_EditableEntityComponent> selectedEntities, vector cursorWorldPosition, int flags)
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformed(SCR_EditableEntityComponent hoveredEntity, notnull set<SCR_EditableEntityComponent> selectedEntities, vector cursorWorldPosition, int flags)
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformOwner(SCR_EditableEntityComponent hoveredEntity, notnull set<SCR_EditableEntityComponent> selectedEntities, vector cursorWorldPosition, int flags, int param = -1)
	{
		array<IEntity> ents = {};
		foreach (SCR_EditableEntityComponent e : selectedEntities)
		{
			if (e && e.GetOwner() && !ents.Contains(e.GetOwner()))
				ents.Insert(e.GetOwner());
		}

		if (hoveredEntity && hoveredEntity.GetOwner() && !ents.Contains(hoveredEntity.GetOwner()))
			ents.Insert(hoveredEntity.GetOwner());

		ROOT_RCW_GmClient.OpenPanel(ents, cursorWorldPosition);
	}
}

//! Client: Cyber Warfare Game Master forms on the AER Game Master dialog. Step 1 picks the action (local form),
//! step 2 shows the server's fields for it, the values go to the server (ROOT_RCW_GmActions).
class ROOT_RCW_GmClient
{
	static const string PICK = "rcw_pick";
	static const string TRACKER = "rcw_tracker";
	protected static ref array<string> s_aTargets = {};		//!< Position refs of targets without replication id
	protected static ref array<RplId> s_aIds = {};			//!< Replication ids of targets
	protected static string s_sPos;
	protected static ref array<int> s_aReadOnly = {};		//!< Field indexes not sent back (read only lists)

	//------------------------------------------------------------------------------------------------
	static void OpenPanel(notnull array<IEntity> ents, vector cursor)
	{
		s_aTargets.Clear();
		s_aIds.Clear();
		foreach (IEntity e : ents)
		{
			RplComponent rpl = RplComponent.Cast(e.FindComponent(RplComponent));
			RplId id = RplId.Invalid();
			if (rpl)
				id = Replication.FindItemId(rpl);

			if (id.IsValid())
				s_aIds.Insert(id);
			else
				s_aTargets.Insert(ROOT_RCW_Ref.Of(e));
		}

		s_sPos = ROOT_RCW_Ref.PosStr(cursor);
		array<string> keys = {};
		array<string> labels = {};
		ROOT_RCW_GmActions.List(keys, labels);
		string what = "cursor position";
		if (!ents.IsEmpty())
			what = string.Format("%1 selected object(s) and the cursor position", ents.Count());

		array<ref ROOT_AER_GmField> fields = {ROOT_AER_GmField.Choice("Action (" + what + ")", keys, labels, keys[0])};
		ROOT_AER_GmDialog.ROOT_RCW_Open(PICK, "Cyber Warfare", fields);
	}

	//------------------------------------------------------------------------------------------------
	//! Player: GPS tracker item used from the inventory.
	static void OpenTracker()
	{
		array<string> v = {"attach", "sweep"};
		array<string> l = {"Plant on the nearest vehicle or person (4 m)", "Sweep nearby vehicles and people for trackers"};
		array<ref ROOT_AER_GmField> fields = {ROOT_AER_GmField.Choice("Action", v, l, "attach")};
		ROOT_AER_GmDialog.ROOT_RCW_Open(TRACKER, "GPS tracker", fields);
	}

	//------------------------------------------------------------------------------------------------
	protected static string Head(string key)
	{
		array<string> f = {key, ROOT_AER_Codec.JoinSub(s_aTargets), s_sPos};
		return ROOT_AER_Codec.Join(f);
	}

	//------------------------------------------------------------------------------------------------
	//! Form submitted.
	static void OnSubmit(string key, notnull array<string> values)
	{
		if (key == TRACKER)
		{
			if (values.IsEmpty())
				return;

			array<string> f = {"", values[0]};
			ROOT_RCW_Net.SendToServer(ROOT_RCW_EOp.GPS_ITEM, ROOT_AER_Codec.Join(f));

			return;
		}

		if (key == PICK)
		{
			if (values.IsEmpty())
				return;

			string action = values[0];
			if (!ROOT_RCW_GmActions.HasFields(action))
			{
				ROOT_RCW_Net.SendToServerIds(ROOT_RCW_EOp.GM_EXEC, s_aIds, Head(action) + ROOT_AER_Codec.Sep1());
				return;
			}

			ROOT_RCW_Net.SendToServerIds(ROOT_RCW_EOp.GM_QUERY, s_aIds, Head(action));
			return;
		}

		foreach (int i, string v : values)
		{
			if (s_aReadOnly.Contains(i))
				values[i] = "";
			else
				values[i] = ROOT_AER_Codec.Clean(v);
		}

		ROOT_RCW_Net.SendToServerIds(ROOT_RCW_EOp.GM_EXEC, s_aIds, Head(key) + ROOT_AER_Codec.Sep1() + ROOT_AER_Codec.JoinSub(values));
	}

	//------------------------------------------------------------------------------------------------
	//! Server answer: key, title, packed fields.
	static void OnFields(array<string> f)
	{
		if (f.Count() < 3)
			return;

		array<ref ROOT_AER_GmField> fields = {};
		ROOT_AER_GmField.Unpack(f[2], fields);
		if (fields.IsEmpty())
			return;

		s_aReadOnly.Clear();
		foreach (int i, ROOT_AER_GmField field : fields)
		{
			if (field.m_sLabel.Contains("(read only)"))
				s_aReadOnly.Insert(i);
		}

		GetGame().GetCallqueue().CallLater(OpenLater, 100, false, f[0], f[1], f[2]);
	}

	//------------------------------------------------------------------------------------------------
	protected static void OpenLater(string key, string title, string packed)
	{
		array<ref ROOT_AER_GmField> fields = {};
		ROOT_AER_GmField.Unpack(packed, fields);
		ROOT_AER_GmDialog.ROOT_RCW_Open(key, title, fields);
	}
}

//! Cyber Warfare forms on the AER Game Master dialog.
modded class ROOT_AER_GmDialog
{
	//------------------------------------------------------------------------------------------------
	static void ROOT_RCW_Open(string key, string title, notnull array<ref ROOT_AER_GmField> fields)
	{
		array<RplId> none = {};
		OpenLocal(key, title, fields, none);
	}

	//------------------------------------------------------------------------------------------------
	override void Submit(notnull array<string> values)
	{
		if (s_sKey.StartsWith("rcw_"))
		{
			string key = s_sKey;
			array<string> copy = {};
			copy.Copy(values);
			Close();
			ROOT_RCW_GmClient.OnSubmit(key, copy);
			return;
		}

		super.Submit(values);
	}
}
