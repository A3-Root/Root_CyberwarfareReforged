//! Registers the desktop apps and server requests once; resets Cyber Warfare state when a game ends.
modded class ArmaReforgerScripted
{
	protected static bool s_bROOT_RCW_Registered;

	//------------------------------------------------------------------------------------------------
	override bool OnGameStart()
	{
		bool res = super.OnGameStart();
		if (!s_bROOT_RCW_Registered)
		{
			s_bROOT_RCW_Registered = true;
			ROOT_AER_API.RegisterExtApp(ROOT_RCW_AppHackerman);
			ROOT_AER_API.RegisterExtApp(ROOT_RCW_AppRemoteAccess);
			ROOT_AER_API.RegisterExtApp(ROOT_RCW_AppCipher);
			ROOT_RCW_GuiCommands.RegisterAll();
		}

		return res;
	}

	//------------------------------------------------------------------------------------------------
	override void OnGameEnd()
	{
		ROOT_RCW_Registry.Reset();
		ROOT_RCW_Tools.Reset();
		ROOT_RCW_Doors.Reset();
		ROOT_RCW_Lights.Reset();
		ROOT_RCW_Gps.Reset();
		ROOT_RCW_Markers.Reset();
		ROOT_RCW_Rubberducky.Reset();
		ROOT_RCW_SettingsManager.Reset();
		ROOT_RCW_SystemModuleComponent.Reset();
		ROOT_RCW_Net.Reset();
		ROOT_RCW_API.Reset();
		super.OnGameEnd();
	}
}
