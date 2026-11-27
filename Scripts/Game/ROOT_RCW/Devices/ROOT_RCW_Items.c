[ComponentEditorProps(category: "Root's Cyber Warfare", description: "GPS tracker item: inventory Use plants it on the nearest vehicle or person, or sweeps for trackers")]
class ROOT_RCW_TrackerItemComponentClass : ScriptComponentClass
{
}

//! GPS tracker item (Prefabs/ROOT_RCW/Items/ROOT_RCW_GpsTracker.et). Planting registers a public GPS device with
//! these values. Locality: Use runs on the client, the request is handled on the server.
class ROOT_RCW_TrackerItemComponent : ScriptComponent
{
	[Attribute("GPS Tracker", desc: "Name of the planted tracker")]
	string m_sTrackerName;

	[Attribute("300", desc: "Tracking time per run (s)", params: "1 86400 1")]
	float m_fTrackTime;

	[Attribute("5", desc: "Seconds between position updates", params: "1 3600 1")]
	float m_fFrequency;

	[Attribute("60", desc: "Seconds the last ping marker stays", params: "0 3600 1")]
	float m_fLastPing;

	//------------------------------------------------------------------------------------------------
	static ROOT_RCW_TrackerItemComponent Of(IEntity e)
	{
		if (!e)
			return null;

		return ROOT_RCW_TrackerItemComponent.Cast(e.FindComponent(ROOT_RCW_TrackerItemComponent));
	}

	//------------------------------------------------------------------------------------------------
	//! A tracker item in the character's inventory.
	static IEntity FindCarried(IEntity character)
	{
		SCR_InventoryStorageManagerComponent inv = SCR_InventoryStorageManagerComponent.Cast(character.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!inv)
			return null;

		array<IEntity> items = {};
		inv.GetItems(items);
		foreach (IEntity i : items)
		{
			if (Of(i))
				return i;
		}

		return null;
	}
}

[ComponentEditorProps(category: "Root's Cyber Warfare", description: "Rubber Ducky flash drive: inserted, it creates the Rubber Ducky login on the computer")]
class ROOT_RCW_RubberduckyComponentClass : ScriptComponentClass
{
}

//! Rubber Ducky flash drive (Prefabs/ROOT_RCW/Items/ROOT_RCW_Rubberducky.et, an AER flash drive). Writes
//! /.rubberducky on its drive; a computer with it mounted gets the Rubber Ducky account (settings).
class ROOT_RCW_RubberduckyComponent : ScriptComponent
{
	[Attribute("0", desc: "Also carries the hacking tools (/hackerman)")]
	protected bool m_bTools;

	//------------------------------------------------------------------------------------------------
	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (GetGame().InPlayMode() && Replication.IsServer())
			GetGame().GetCallqueue().CallLater(Prepare, 1000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Prepare()
	{
		ROOT_AER_UsbDriveComponent drive = ROOT_AER_UsbDriveComponent.Of(GetOwner());
		if (!drive || !drive.GetFilesystem())
			return;

		string err;
		drive.GetFilesystem().WriteFile("/" + ROOT_RCW_Rubberducky.MARKER, "quack", "root", false, err, ROOT_AER_FsNode.PERM_PUBLIC_FILE, "root");
		if (m_bTools)
			ROOT_RCW_Tools.InstallOnDrive(drive, err);

		ROOT_RCW_Tools.StartPolling();
	}
}

//! Server: Rubber Ducky account on computers with a Rubber Ducky drive mounted.
class ROOT_RCW_Rubberducky
{
	static const string MARKER = ".rubberducky";
	protected static ref array<ROOT_AER_ComputerComponent> s_aSeeded = {};

	//------------------------------------------------------------------------------------------------
	static void Check(ROOT_AER_ComputerComponent c)
	{
		ROOT_RCW_Settings s = ROOT_RCW_SettingsManager.Get();
		if (!s.m_bRubberduckyCredentials || s_aSeeded.Contains(c))
			return;

		for (int p = 0; p < c.GetUsbPortCount(); p++)
		{
			if (!c.IsMounted(p))
				continue;

			ROOT_AER_UsbSlot slot = c.GetUsbDrive(p);
			if (!slot || !slot.GetFilesystem() || !slot.GetFilesystem().Exists("/" + MARKER))
				continue;

			if (!c.HasUser(s.m_sRubberduckyUser))
				ROOT_AER_API.AddUser(c.GetOwner(), s.m_sRubberduckyUser, s.m_sRubberduckyPassword, true);

			s_aSeeded.Insert(c);
			ROOT_AER_Shell.WriteLog(c, "/var/log/auth.log", "usb: HID device registered, account " + s.m_sRubberduckyUser + " created");
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		s_aSeeded.Clear();
	}
}
