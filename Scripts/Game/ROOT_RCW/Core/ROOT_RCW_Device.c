//! One registered hackable device (server). Type specific fields are unused by other types.
class ROOT_RCW_Device : Managed
{
	int m_iId;
	int m_iType;
	string m_sName;
	IEntity m_Entity;
	vector m_vPos;					//!< Last known position
	bool m_bPublic;					//!< Every laptop (except m_aExcluded) may use it
	ref array<string> m_aLinks = {};	//!< Laptop keys with access
	ref array<string> m_aExcluded = {};	//!< Laptop keys a public device skips
	bool m_bAllowLocation = true;	//!< Listings show its grid
	float m_fCost = -1;				//!< Wh per operation, -1 = setting
	string m_sCode;					//!< Identifier code
	bool m_bCodeGrants = true;		//!< Entering the code grants access
	int m_iStrikes;					//!< Cleanup passes with no object

	// Doors
	bool m_bUnbreachable;
	ref array<bool> m_aDoorLocks = {};

	// Lights / power grid
	bool m_bOn = true;

	// Vehicles and drones
	bool m_bFuel = true;
	bool m_bSpeed = true;
	bool m_bBrakes = true;
	bool m_bLights = true;
	bool m_bEngine = true;
	bool m_bAlarm = true;
	float m_fFuelMin = 0;
	float m_fFuelMax = 100;
	float m_fSpeedMin = -50;
	float m_fSpeedMax = 50;
	float m_fBrakesMin = 1;
	float m_fBrakesMax = 10;
	int m_iLightsMax = 0;			//!< 0 = unlimited toggles
	float m_fLightsCooldown = 0;
	int m_iEngineMax = 0;
	float m_fEngineCooldown = 0;
	float m_fAlarmMin = 1;
	float m_fAlarmMax = 30;
	int m_iLightsToggles;
	float m_fLightsLast = -1000;
	int m_iEngineToggles;
	float m_fEngineLast = -1000;

	// Database
	string m_sFileName;
	string m_sContent;
	int m_iFileSize = 1;			//!< Download seconds when no virtual size is set
	string m_sVirtualSize;			//!< "800MB" or bytes; download time from the AER network speed
	int m_iEncryption;				//!< ROOT_AER_Encryption id, 0 = plain
	string m_sEncryptionKey;
	int m_iExecCustom = -1;			//!< Custom device activated after a download, -1 = none

	// Custom
	int m_iOnEffect;
	int m_iOffEffect;
	ResourceName m_sEffectPrefab;
	bool m_bActive;

	// GPS
	float m_fTrackTime = 60;
	float m_fTrackFrequency = 5;
	float m_fLastPing = 30;
	string m_sMarker;
	bool m_bRetrack = true;
	bool m_bHidden;
	string m_sStatus = "Untracked";
	ref array<string> m_aRecipients = {};	//!< Faction keys that also see the markers

	// Power grid
	float m_fRadius = 100;
	vector m_vAreaCenter;
	float m_fAreaA;					//!< 0 = radius around the generator
	float m_fAreaB;
	float m_fAreaAngle;
	bool m_bAreaRect;
	bool m_bOverload = true;
	ResourceName m_sExplosion;
	ref array<string> m_aExcludedPrefabs = {};
	bool m_bDestroyed;

	//------------------------------------------------------------------------------------------------
	string Key()
	{
		return m_iType.ToString() + ":" + m_iId.ToString();
	}

	//------------------------------------------------------------------------------------------------
	vector Pos()
	{
		if (m_Entity)
			m_vPos = m_Entity.GetOrigin();

		return m_vPos;
	}

	//------------------------------------------------------------------------------------------------
	bool IsAlive()
	{
		return m_Entity && !ROOT_AER_Util.IsDestroyed(m_Entity);
	}

	//------------------------------------------------------------------------------------------------
	//! Six figure grid reference.
	string Grid()
	{
		vector p = Pos();
		int x = p[0] / 10;
		int z = p[2] / 10;
		return ROOT_AER_Util.PadLeft(x.ToString(), 4, "0") + " " + ROOT_AER_Util.PadLeft(z.ToString(), 4, "0");
	}
}

//! Registered hackable laptop (station) and its tools.
class ROOT_RCW_Station : Managed
{
	string m_sKey;
	string m_sName;
	string m_sToolsPath;		//!< Empty = no tools installed
	bool m_bBackdoor;			//!< Debug backdoor: every device is accessible
	ROOT_AER_ComputerComponent m_Computer;
}
