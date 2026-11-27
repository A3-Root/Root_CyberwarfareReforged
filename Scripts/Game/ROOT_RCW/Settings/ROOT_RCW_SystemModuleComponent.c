[ComponentEditorProps(category: "Root's Cyber Warfare", description: "RCW System module: mission-wide Cyber Warfare settings")]
class ROOT_RCW_SystemModuleComponentClass : ScriptComponentClass
{
}

//! RCW System module (Prefabs/ROOT_RCW/Systems/ROOT_RCW_SystemModule.et). Its settings replace the mission header
//! and Configs/ROOT_RCW/Settings.conf. The first module placed is active.
//! Locality: server reads the settings; clients receive the client values.
class ROOT_RCW_SystemModuleComponent : ScriptComponent
{
	[Attribute(desc: "Cyber Warfare settings of the mission. Empty = mission header or defaults.")]
	protected ref ROOT_RCW_Settings m_Settings;

	protected static ROOT_RCW_SystemModuleComponent s_Active;

	//------------------------------------------------------------------------------------------------
	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!GetGame().InPlayMode() || !Replication.IsServer() || s_Active)
			return;

		s_Active = this;
		if (!m_Settings)
			m_Settings = ROOT_RCW_SettingsManager.Get();

		ROOT_RCW_SettingsManager.SetModuleSettings(m_Settings);
		GetGame().GetCallqueue().CallLater(ROOT_RCW_SettingsManager.Broadcast, 0, false);
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnDelete(IEntity owner)
	{
		if (s_Active == this)
			s_Active = null;

		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	static bool IsModule(IEntity ent)
	{
		return ent && ent.FindComponent(ROOT_RCW_SystemModuleComponent) != null;
	}

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		s_Active = null;
	}
}
