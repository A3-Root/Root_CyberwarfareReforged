//! World Editor device setup shared by ROOT_RCW_HackableComponent and ROOT_RCW_ModuleComponent.
[BaseContainerProps()]
class ROOT_RCW_DeviceSetup
{
	[Attribute("1", UIWidgets.ComboBox, "Device type", enums: { ParamEnum("Doors", "1"), ParamEnum("Lights", "2"), ParamEnum("Drone", "3"), ParamEnum("Database", "4"), ParamEnum("Custom", "5"), ParamEnum("GPS tracker", "6"), ParamEnum("Vehicle", "7"), ParamEnum("Power grid", "8") })]
	int m_iType;

	[Attribute("", desc: "Name, empty = object name (database: file name)")]
	string m_sName;

	[Attribute("1", desc: "Public: every laptop has access")]
	bool m_bPublic;

	[Attribute("0", desc: "Public for laptops registered later only")]
	bool m_bFutureOnly;

	[Attribute("", desc: "Entity names of laptops with access")]
	ref array<string> m_aLinkedLaptops;

	[Attribute("1", desc: "Listings show the grid")]
	bool m_bAllowLocation;

	[Attribute("-1", desc: "Wh per operation, -1 = setting")]
	float m_fCost;

	[Attribute("", desc: "Identifier code, empty = random")]
	string m_sIdentifier;

	[Attribute("1", desc: "Identifier grants access")]
	bool m_bIdentifierGrants;

	[Attribute("-1", UIWidgets.ComboBox, "Doors: start state", enums: { ParamEnum("Setting", "-1"), ParamEnum("Unchanged", "0"), ParamEnum("Open", "1"), ParamEnum("Closed", "2"), ParamEnum("Locked open", "3"), ParamEnum("Locked closed", "4"), ParamEnum("Unlocked", "5") })]
	int m_iDoorStartState;

	[Attribute("1", desc: "Vehicle: fuel control")]
	bool m_bFuel;
	[Attribute("1", desc: "Vehicle: speed control")]
	bool m_bSpeed;
	[Attribute("1", desc: "Vehicle: brakes control")]
	bool m_bBrakes;
	[Attribute("1", desc: "Vehicle: lights control")]
	bool m_bLights;
	[Attribute("1", desc: "Vehicle: engine control")]
	bool m_bEngine;
	[Attribute("1", desc: "Vehicle: alarm control")]
	bool m_bAlarm;
	[Attribute("0 100 0", desc: "Vehicle: fuel min, max (%)")]
	vector m_vFuel;
	[Attribute("-50 50 0", desc: "Vehicle: speed min, max (km/h)")]
	vector m_vSpeed;
	[Attribute("1 10 0", desc: "Vehicle: brakes min, max (m/s2)")]
	vector m_vBrakes;
	[Attribute("0 0 0", desc: "Vehicle: lights max toggles (0 = unlimited), cooldown s")]
	vector m_vLights;
	[Attribute("0 0 0", desc: "Vehicle: engine max toggles (0 = unlimited), cooldown s")]
	vector m_vEngine;
	[Attribute("1 30 0", desc: "Vehicle: alarm min, max (s)")]
	vector m_vAlarm;

	[Attribute("", UIWidgets.EditBoxMultiline, desc: "Database: content")]
	string m_sContent;
	[Attribute("10", desc: "Database: download seconds")]
	int m_iSeconds;
	[Attribute("", desc: "Database: virtual size, e.g. 800MB")]
	string m_sVirtualSize;
	[Attribute("0", desc: "Database: AER encryption id (0 none, 1 Caesar ... 15 Integer)")]
	int m_iEncryption;
	[Attribute("", desc: "Database: key, empty = default")]
	string m_sKey;
	[Attribute("-1", desc: "Database: custom device id activated after download")]
	int m_iExecCustom;

	[Attribute("0", desc: "Custom: effect on activate (ROOT_RCW_ECustomEffect)")]
	int m_iOnEffect;
	[Attribute("0", desc: "Custom: effect on deactivate")]
	int m_iOffEffect;
	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Custom: spawned prefab", params: "et")]
	ResourceName m_sEffectPrefab;

	[Attribute("60", desc: "GPS: tracking time s")]
	float m_fTrackTime;
	[Attribute("5", desc: "GPS: update every s")]
	float m_fFrequency;
	[Attribute("30", desc: "GPS: last ping stays s")]
	float m_fLastPing;
	[Attribute("", desc: "GPS: marker text")]
	string m_sMarker;
	[Attribute("1", desc: "GPS: can be tracked again")]
	bool m_bRetrack;
	[Attribute("0", desc: "GPS: hidden (identifier code only)")]
	bool m_bHidden;
	[Attribute("", desc: "GPS: faction keys that also see the markers")]
	ref array<string> m_aRecipients;

	[Attribute("100", desc: "Power grid: effect radius m")]
	float m_fRadius;
	[Attribute("1", desc: "Power grid: overload allowed")]
	bool m_bOverload;
	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Power grid: explosion prefab, empty = default", params: "et")]
	ResourceName m_sExplosion;
	[Attribute("", desc: "Power grid: excluded prefab name parts")]
	ref array<string> m_aExcluded;

	//------------------------------------------------------------------------------------------------
	//! Server: registers one object with these values.
	ROOT_RCW_Device Register(IEntity e)
	{
		ROOT_RCW_Device d;
		switch (m_iType)
		{
			case ROOT_RCW_EType.DOOR: d = ROOT_RCW_API.AddDoors(e, m_sName, m_iDoorStartState); break;
			case ROOT_RCW_EType.LIGHT: d = ROOT_RCW_API.AddLight(e, m_sName); break;
			case ROOT_RCW_EType.DRONE: d = ROOT_RCW_API.AddVehicle(e, true, m_sName); break;
			case ROOT_RCW_EType.VEHICLE: d = ROOT_RCW_API.AddVehicle(e, false, m_sName); break;
			case ROOT_RCW_EType.DATABASE: d = ROOT_RCW_API.AddDatabase(e, m_sName, m_sContent, m_iSeconds, m_sVirtualSize, m_iEncryption, m_sKey, m_iExecCustom); break;
			case ROOT_RCW_EType.CUSTOM: d = ROOT_RCW_API.AddCustomDevice(e, m_sName, m_iOnEffect, m_iOffEffect, m_sEffectPrefab); break;
			case ROOT_RCW_EType.GPS: d = ROOT_RCW_API.AddGpsTracker(e, m_sName, m_fTrackTime, m_fFrequency, m_fLastPing, m_sMarker, m_bRetrack, m_bHidden); break;
			case ROOT_RCW_EType.POWERGRID: d = ROOT_RCW_API.AddPowerGrid(e, m_sName, m_fRadius, m_bOverload, m_sExplosion, m_aExcluded); break;
		}

		if (!d)
			return null;

		d.m_bFuel = m_bFuel;
		d.m_bSpeed = m_bSpeed;
		d.m_bBrakes = m_bBrakes;
		d.m_bLights = m_bLights;
		d.m_bEngine = m_bEngine;
		d.m_bAlarm = m_bAlarm;
		d.m_fFuelMin = m_vFuel[0];
		d.m_fFuelMax = m_vFuel[1];
		d.m_fSpeedMin = m_vSpeed[0];
		d.m_fSpeedMax = m_vSpeed[1];
		d.m_fBrakesMin = m_vBrakes[0];
		d.m_fBrakesMax = m_vBrakes[1];
		d.m_iLightsMax = m_vLights[0];
		d.m_fLightsCooldown = m_vLights[1];
		d.m_iEngineMax = m_vEngine[0];
		d.m_fEngineCooldown = m_vEngine[1];
		d.m_fAlarmMin = m_vAlarm[0];
		d.m_fAlarmMax = m_vAlarm[1];
		if (m_aRecipients)
			d.m_aRecipients.Copy(m_aRecipients);

		d.m_bAllowLocation = m_bAllowLocation;
		d.m_fCost = m_fCost;
		ROOT_RCW_API.SetPublic(d, m_bPublic, m_bFutureOnly);
		if (m_aLinkedLaptops)
		{
			array<IEntity> laptops = {};
			foreach (string n : m_aLinkedLaptops)
			{
				IEntity l = GetGame().GetWorld().FindEntityByName(n);
				if (l)
					laptops.Insert(l);
			}

			ROOT_RCW_API.LinkDevice(d, laptops);
		}

		if (!m_sIdentifier.IsEmpty() || !m_bIdentifierGrants)
			ROOT_RCW_API.SetDeviceIdentifier(d, m_sIdentifier, m_bIdentifierGrants);

		return d;
	}
}

[ComponentEditorProps(category: "Root's Cyber Warfare", description: "Registers its object as a hackable device at mission start")]
class ROOT_RCW_HackableComponentClass : ScriptComponentClass
{
}

//! World Editor: makes its object a hackable device (server, 2 s after start so laptops exist).
class ROOT_RCW_HackableComponent : ScriptComponent
{
	[Attribute(desc: "Device setup")]
	protected ref ROOT_RCW_DeviceSetup m_Setup;

	//------------------------------------------------------------------------------------------------
	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (GetGame().InPlayMode() && Replication.IsServer() && m_Setup)
			GetGame().GetCallqueue().CallLater(Apply, 2000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Apply()
	{
		if (GetOwner())
			m_Setup.Register(GetOwner());
	}
}

[ComponentEditorProps(category: "Root's Cyber Warfare", description: "Registers named objects and / or every matching object in its radius")]
class ROOT_RCW_ModuleComponentClass : ScriptComponentClass
{
}

//! World Editor module (Prefabs/ROOT_RCW/Systems/ROOT_RCW_Module.et): registers the named objects ("synced") and
//! every matching object within m_fRadius ("area"), as set by m_iRegister. Server, 2 s after start.
class ROOT_RCW_ModuleComponent : ScriptComponent
{
	[Attribute("2", UIWidgets.ComboBox, "Register", enums: { ParamEnum("Named objects", "0"), ParamEnum("Area", "1"), ParamEnum("Both", "2") })]
	protected int m_iRegister;

	[Attribute("", desc: "Entity names of objects to register")]
	protected ref array<string> m_aObjects;

	[Attribute("50", desc: "Area radius m")]
	protected float m_fRadius;

	[Attribute(desc: "Device setup")]
	protected ref ROOT_RCW_DeviceSetup m_Setup;

	//------------------------------------------------------------------------------------------------
	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (GetGame().InPlayMode() && Replication.IsServer() && m_Setup)
			GetGame().GetCallqueue().CallLater(Apply, 2000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Apply()
	{
		array<IEntity> targets = {};
		if (m_iRegister != 1 && m_aObjects)
		{
			foreach (string n : m_aObjects)
			{
				IEntity e = GetGame().GetWorld().FindEntityByName(n);
				if (e && !targets.Contains(e))
					targets.Insert(e);
			}
		}

		if (m_iRegister != 0)
		{
			array<IEntity> none = {};
			array<IEntity> found = {};
			ROOT_RCW_GmActions.Targets(m_Setup.m_iType, none, GetOwner().GetOrigin(), Math.Max(m_fRadius, 0.1), found);
			foreach (IEntity f : found)
			{
				if (f != GetOwner() && !targets.Contains(f))
					targets.Insert(f);
			}
		}

		if (m_Setup.m_iType == ROOT_RCW_EType.DATABASE)
		{
			IEntity host;
			if (!targets.IsEmpty())
				host = targets[0];

			m_Setup.Register(host);
			return;
		}

		foreach (IEntity t : targets)
		{
			m_Setup.Register(t);
		}
	}
}

[ComponentEditorProps(category: "Root's Cyber Warfare", description: "Hackable laptop: station registration and hacking tools at mission start")]
class ROOT_RCW_LaptopComponentClass : ScriptComponentClass
{
}

//! World Editor: on an AER computer, registers it as a hackable laptop and installs the tools (server).
class ROOT_RCW_LaptopComponent : ScriptComponent
{
	[Attribute("", desc: "Laptop name, empty = hostname")]
	protected string m_sName;

	[Attribute("1", desc: "Install the hacking tools")]
	protected bool m_bTools;

	[Attribute("", desc: "Tools directory, empty = setting")]
	protected string m_sToolsPath;

	[Attribute("0", desc: "Debug backdoor: every device accessible")]
	protected bool m_bBackdoor;

	//------------------------------------------------------------------------------------------------
	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (GetGame().InPlayMode() && Replication.IsServer())
			GetGame().GetCallqueue().CallLater(Apply, 1500, false);
	}

	//------------------------------------------------------------------------------------------------
	protected int m_iTries;

	//------------------------------------------------------------------------------------------------
	//! Retried for 30 s until the computer has its filesystem.
	protected void Apply()
	{
		ROOT_RCW_API.RegisterLaptop(GetOwner(), m_sName);
		if (!m_bTools || ROOT_RCW_API.AddHackingTools(GetOwner(), m_sToolsPath, m_bBackdoor))
			return;

		m_iTries++;
		if (m_iTries < 20)
			GetGame().GetCallqueue().CallLater(Apply, 1500, false);
	}
}
