//! Active Cyber Warfare settings. Server: RCW System module, else mission header, else Configs/ROOT_RCW/Settings.conf.
//! Client: values received from the server (ROOT_RCW_EOp.SETTINGS).
class ROOT_RCW_SettingsManager
{
	static const ResourceName DEFAULTS = "{A0641FC5514245A9}Configs/ROOT_RCW/Settings.conf";
	protected static ref ROOT_RCW_Settings s_Settings;

	//------------------------------------------------------------------------------------------------
	static ROOT_RCW_Settings Get()
	{
		if (s_Settings)
			return s_Settings;

		SCR_MissionHeader header = SCR_MissionHeader.Cast(GetGame().GetMissionHeader());
		if (header && header.m_ROOT_RCW_Settings)
			s_Settings = header.m_ROOT_RCW_Settings;
		else
			s_Settings = SCR_ConfigHelperT<ROOT_RCW_Settings>.GetConfigObject(DEFAULTS);

		if (!s_Settings)
			s_Settings = new ROOT_RCW_Settings();

		return s_Settings;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: settings of the active RCW System module.
	static void SetModuleSettings(ROOT_RCW_Settings settings)
	{
		if (settings)
			s_Settings = settings;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: sends the client values to every player.
	static void Broadcast()
	{
		ROOT_RCW_Net.SendToAll(ROOT_RCW_EOp.SETTINGS, Get().PackClient());
	}

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		s_Settings = null;
	}
}

//! Adds Cyber Warfare settings to the mission header.
modded class SCR_MissionHeader
{
	[Attribute(desc: "Root's Cyber Warfare Reforged settings. Empty = defaults.")]
	ref ROOT_RCW_Settings m_ROOT_RCW_Settings;
}
