//! Server: hacking tools. Installed on a laptop as program files in its tools directory (added to the shell PATH),
//! or on a flash drive in /hackerman; a mounted tools drive installs the programs in /opt/hackerman until removed.
class ROOT_RCW_Tools
{
	static const string MARKER = ".rcwtools";
	static const string USB_DIR = "/hackerman";
	static const string USB_INSTALL = "/opt/hackerman";

	protected static ref array<ROOT_AER_ComputerComponent> s_aUsbInstalled = {};
	protected static bool s_bPolling;

	//------------------------------------------------------------------------------------------------
	static void Names(notnull array<string> names)
	{
		array<string> n = {"guide", "devices", "door", "light", "changedrone", "disabledrone", "download", "custom", "gpstrack", "vehicle", "powergrid", "netscan", "hackssh"};
		names.Copy(n);
	}

	//------------------------------------------------------------------------------------------------
	//! Adds a directory to the shell PATH of every computer (programs there run by name).
	static void AddPath(string dir)
	{
		array<string> path = ROOT_AER_Shell.GetPath();
		if (!dir.IsEmpty() && !path.Contains(dir))
			path.Insert(dir);
	}

	//------------------------------------------------------------------------------------------------
	static string Normalize(string path)
	{
		string p = path.Trim();
		if (p.IsEmpty())
			p = ROOT_RCW_SettingsManager.Get().m_sDefaultToolsPath;

		if (!p.StartsWith("/"))
			p = "/" + p;

		while (p.Length() > 1 && p.EndsWith("/"))
		{
			p = p.Substring(0, p.Length() - 1);
		}

		return p;
	}

	//------------------------------------------------------------------------------------------------
	//! Writes the programs into dir on a filesystem.
	protected static bool WritePrograms(ROOT_AER_Filesystem fs, string dir, out string reason)
	{
		string err;
		if (!fs.Exists(dir) && !fs.CreateDir(dir, "root", "root", ROOT_AER_FsNode.PERM_PUBLIC_DIR, err, true))
		{
			reason = err;
			return false;
		}

		array<string> names = {};
		Names(names);
		foreach (string n : names)
		{
			if (!fs.WriteFile(dir + "/" + n, ROOT_AER_CommandRegistry.MARKER + n, "root", false, err, 47, "root"))
			{
				reason = err;
				return false;
			}
		}

		fs.WriteFile(dir + "/" + MARKER, "Hackerman toolset", "root", false, err, ROOT_AER_FsNode.PERM_PUBLIC_FILE, "root");
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Installs the tools on a computer. Registers it as a station when it is not one yet.
	static bool Install(ROOT_AER_ComputerComponent c, string path, bool backdoor, out string reason)
	{
		if (!c || !c.GetFilesystem())
		{
			reason = "No filesystem.";
			return false;
		}

		path = Normalize(path);
		if (!WritePrograms(c.GetFilesystem(), path, reason))
			return false;

		array<string> names = {};
		Names(names);
		foreach (string n : names)
		{
			c.MarkInstalled(n);
		}

		AddPath(path);
		ROOT_RCW_Station s = ROOT_RCW_Registry.Get().GetStation(c, true);
		s.m_sToolsPath = path;
		s.m_bBackdoor = backdoor;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Puts the tools on a flash drive.
	static bool InstallOnDrive(ROOT_AER_UsbDriveComponent drive, out string reason)
	{
		if (!drive || !drive.GetFilesystem())
		{
			reason = "No flash drive.";
			return false;
		}

		StartPolling();
		return WritePrograms(drive.GetFilesystem(), USB_DIR, reason);
	}

	//------------------------------------------------------------------------------------------------
	static bool Remove(ROOT_AER_ComputerComponent c)
	{
		ROOT_RCW_Station s = ROOT_RCW_Registry.Get().GetStation(c);
		if (!s || s.m_sToolsPath.IsEmpty())
			return false;

		RemovePrograms(c.GetFilesystem(), s.m_sToolsPath);
		s.m_sToolsPath = "";
		s.m_bBackdoor = false;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static void RemovePrograms(ROOT_AER_Filesystem fs, string dir)
	{
		if (!fs)
			return;

		string err;
		array<string> names = {};
		Names(names);
		names.Insert(MARKER);
		foreach (string n : names)
		{
			fs.Remove(dir + "/" + n, "root", false, err);
		}
	}

	//------------------------------------------------------------------------------------------------
	static bool IsInstalled(ROOT_AER_ComputerComponent c)
	{
		ROOT_RCW_Station s = ROOT_RCW_Registry.Get().GetStation(c);
		return s && !s.m_sToolsPath.IsEmpty() && c.GetFilesystem() && c.GetFilesystem().Exists(s.m_sToolsPath + "/" + MARKER);
	}

	//------------------------------------------------------------------------------------------------
	static string ToolsPath(ROOT_AER_ComputerComponent c)
	{
		ROOT_RCW_Station s = ROOT_RCW_Registry.Get().GetStation(c);
		if (s && IsInstalled(c))
			return s.m_sToolsPath;

		if (UsbToolsPort(c) >= 0)
			return USB_INSTALL;

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Port of a mounted drive holding the tools, -1 = none.
	static int UsbToolsPort(ROOT_AER_ComputerComponent c)
	{
		if (!c)
			return -1;

		for (int p = 0; p < c.GetUsbPortCount(); p++)
		{
			if (!c.IsMounted(p))
				continue;

			ROOT_AER_UsbSlot slot = c.GetUsbDrive(p);
			if (slot && slot.GetFilesystem() && slot.GetFilesystem().Exists(USB_DIR + "/" + MARKER))
				return p;
		}

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	static void StartPolling()
	{
		if (s_bPolling)
			return;

		s_bPolling = true;
		AddPath(USB_INSTALL);
		GetGame().GetCallqueue().CallLater(Poll, 2000, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Installs the programs on computers with a tools drive mounted, removes them when the drive is gone.
	protected static void Poll()
	{
		array<ROOT_AER_ComputerComponent> all = {};
		ROOT_AER_Manager.Get().GetComputers(all);
		foreach (ROOT_AER_ComputerComponent c : all)
		{
			if (!c || !c.GetFilesystem())
				continue;

			ROOT_RCW_Rubberducky.Check(c);
			bool has = UsbToolsPort(c) >= 0;
			bool installed = s_aUsbInstalled.Contains(c);
			if (has && !installed)
			{
				string reason;
				if (WritePrograms(c.GetFilesystem(), USB_INSTALL, reason))
				{
					array<string> names = {};
					Names(names);
					foreach (string n : names)
					{
						c.MarkInstalled(n);
					}

					s_aUsbInstalled.Insert(c);
				}
			}
			else if (!has && installed)
			{
				RemovePrograms(c.GetFilesystem(), USB_INSTALL);
				s_aUsbInstalled.RemoveItem(c);
			}
		}

		for (int i = s_aUsbInstalled.Count() - 1; i >= 0; i--)
		{
			if (!s_aUsbInstalled[i])
				s_aUsbInstalled.Remove(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		GetGame().GetCallqueue().Remove(Poll);
		s_aUsbInstalled.Clear();
		s_bPolling = false;
	}
}
