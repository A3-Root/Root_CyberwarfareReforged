class ROOT_RCW_Cmd_Guide : ROOT_RCW_ToolCommand
{
	override string GetName() { return "guide"; }
	override string GetDescription() { return "Hacking tools overview"; }
	override string GetManual() { return ROOT_RCW_Manuals.Get("guide"); }

	override protected void Exec(ROOT_AER_ShellContext ctx, array<string> args, array<ROOT_AER_ComputerComponent> computers)
	{
		Print(ctx, GetManual());
	}
}

class ROOT_RCW_Cmd_Devices : ROOT_RCW_ToolCommand
{
	override string GetName() { return "devices"; }
	override string GetDescription() { return "List accessible hackable devices"; }
	override string GetManual() { return ROOT_RCW_Manuals.Get("devices"); }

	override protected void Exec(ROOT_AER_ShellContext ctx, array<string> args, array<ROOT_AER_ComputerComponent> computers)
	{
		if (args.IsEmpty())
		{
			ctx.Err("Usage: devices <type> [deviceId]. Type 'devices help'.");
			return;
		}

		bool all;
		int type = ROOT_RCW_Type.FromKey(args[0], all);
		if (type < 0)
		{
			ctx.Err("Error: unknown device type '" + args[0] + "'.");
			return;
		}

		array<string> lines = {};
		if (args.Count() > 1 && !all)
		{
			string reason;
			ROOT_RCW_Device d = ROOT_RCW_Access.Resolve(computers, type, args[1], reason);
			if (!d)
			{
				ctx.Err(reason);
				return;
			}

			ROOT_RCW_Listing.Details(d, lines);
			Print(ctx, ROOT_AER_Util.JoinFrom(lines, 0, "\n"));
			return;
		}

		array<ROOT_RCW_Device> list = {};
		ROOT_RCW_Access.Accessible(computers, type, list);
		for (int t = ROOT_RCW_EType.DOOR; t <= ROOT_RCW_EType.POWERGRID; t++)
		{
			if (all || t == type)
				ROOT_RCW_Listing.Lines(list, t, lines);
		}

		foreach (string l : lines)
		{
			ctx.Out(l);
		}
	}
}

class ROOT_RCW_Cmd_Door : ROOT_RCW_ToolCommand
{
	override string GetName() { return "door"; }
	override string GetDescription() { return "Open, close, lock or unlock building doors"; }
	override string GetManual() { return ROOT_RCW_Manuals.Get("door"); }

	override protected void Exec(ROOT_AER_ShellContext ctx, array<string> args, array<ROOT_AER_ComputerComponent> computers)
	{
		if (args.Count() < 3)
		{
			ctx.Err("Usage: door <BuildingID> <DoorID|a> <state>. Type 'door help'.");
			return;
		}

		string reason;
		ROOT_RCW_Op op = ROOT_RCW_Ops.Door(ctx.m_Session.m_Computer, computers, ctx.m_Session.m_iPlayerId, args[0], args[1], args[2], reason);
		Confirm(ctx, op, reason);
	}
}

class ROOT_RCW_Cmd_Light : ROOT_RCW_ToolCommand
{
	override string GetName() { return "light"; }
	override string GetDescription() { return "Turn lights on or off"; }
	override string GetManual() { return ROOT_RCW_Manuals.Get("light"); }

	override protected void Exec(ROOT_AER_ShellContext ctx, array<string> args, array<ROOT_AER_ComputerComponent> computers)
	{
		if (args.Count() < 2)
		{
			ctx.Err("Usage: light <LightID|a> <on|off>. Type 'light help'.");
			return;
		}

		string reason;
		ROOT_RCW_Op op = ROOT_RCW_Ops.Light(ctx.m_Session.m_Computer, computers, ctx.m_Session.m_iPlayerId, args[0], args[1], reason);
		Confirm(ctx, op, reason);
	}
}

class ROOT_RCW_Cmd_ChangeDrone : ROOT_RCW_ToolCommand
{
	override string GetName() { return "changedrone"; }
	override string GetDescription() { return "Change the faction of a drone"; }
	override string GetManual() { return ROOT_RCW_Manuals.Get("changedrone"); }

	override protected void Exec(ROOT_AER_ShellContext ctx, array<string> args, array<ROOT_AER_ComputerComponent> computers)
	{
		if (args.Count() < 2)
		{
			ctx.Err("Usage: changedrone <DroneID|a> <west|east|guer|civ>. Type 'changedrone help'.");
			return;
		}

		string reason;
		ROOT_RCW_Op op = ROOT_RCW_Ops.Drone(ctx.m_Session.m_Computer, computers, ctx.m_Session.m_iPlayerId, args[0], false, args[1], reason);
		Confirm(ctx, op, reason);
	}
}

class ROOT_RCW_Cmd_DisableDrone : ROOT_RCW_ToolCommand
{
	override string GetName() { return "disabledrone"; }
	override string GetDescription() { return "Destroy a drone"; }
	override string GetManual() { return ROOT_RCW_Manuals.Get("disabledrone"); }

	override protected void Exec(ROOT_AER_ShellContext ctx, array<string> args, array<ROOT_AER_ComputerComponent> computers)
	{
		if (args.IsEmpty())
		{
			ctx.Err("Usage: disabledrone <DroneID|a>. Type 'disabledrone help'.");
			return;
		}

		string reason;
		ROOT_RCW_Op op = ROOT_RCW_Ops.Drone(ctx.m_Session.m_Computer, computers, ctx.m_Session.m_iPlayerId, args[0], true, "", reason);
		Confirm(ctx, op, reason);
	}
}

class ROOT_RCW_Cmd_Custom : ROOT_RCW_ToolCommand
{
	override string GetName() { return "custom"; }
	override string GetDescription() { return "Activate or deactivate custom devices"; }
	override string GetManual() { return ROOT_RCW_Manuals.Get("custom"); }

	override protected void Exec(ROOT_AER_ShellContext ctx, array<string> args, array<ROOT_AER_ComputerComponent> computers)
	{
		if (args.Count() < 2)
		{
			ctx.Err("Usage: custom <DeviceID> <activate|deactivate>. Type 'custom help'.");
			return;
		}

		string reason;
		ROOT_RCW_Op op = ROOT_RCW_Ops.Custom(ctx.m_Session.m_Computer, computers, ctx.m_Session.m_iPlayerId, args[0], args[1], reason);
		Confirm(ctx, op, reason);
	}
}

class ROOT_RCW_Cmd_GpsTrack : ROOT_RCW_ToolCommand
{
	override string GetName() { return "gpstrack"; }
	override string GetDescription() { return "Track a GPS tracker on the map"; }
	override string GetManual() { return ROOT_RCW_Manuals.Get("gpstrack"); }

	override protected void Exec(ROOT_AER_ShellContext ctx, array<string> args, array<ROOT_AER_ComputerComponent> computers)
	{
		if (args.IsEmpty())
		{
			ctx.Err("Usage: gpstrack <TrackerID|Identifier>. Type 'gpstrack help'.");
			return;
		}

		string reason;
		ROOT_RCW_Op op = ROOT_RCW_Ops.Gps(ctx.m_Session.m_Computer, computers, ctx.m_Session.m_iPlayerId, args[0], reason);
		Confirm(ctx, op, reason);
	}
}

class ROOT_RCW_Cmd_Vehicle : ROOT_RCW_ToolCommand
{
	override string GetName() { return "vehicle"; }
	override string GetDescription() { return "Hack vehicle systems"; }
	override string GetManual() { return ROOT_RCW_Manuals.Get("vehicle"); }

	override protected void Exec(ROOT_AER_ShellContext ctx, array<string> args, array<ROOT_AER_ComputerComponent> computers)
	{
		if (args.Count() < 3)
		{
			ctx.Err("Error: Invalid syntax. Use: vehicle <VehicleID> <action> <value>");
			return;
		}

		string reason;
		ROOT_RCW_Op op = ROOT_RCW_Ops.Vehicle(ctx.m_Session.m_Computer, computers, ctx.m_Session.m_iPlayerId, args[0], args[1], args[2], reason);
		Confirm(ctx, op, reason);
	}
}

class ROOT_RCW_Cmd_PowerGrid : ROOT_RCW_ToolCommand
{
	override string GetName() { return "powergrid"; }
	override string GetDescription() { return "Control power grids"; }
	override string GetManual() { return ROOT_RCW_Manuals.Get("powergrid"); }

	override protected void Exec(ROOT_AER_ShellContext ctx, array<string> args, array<ROOT_AER_ComputerComponent> computers)
	{
		if (args.Count() < 2)
		{
			ctx.Err("Usage: powergrid <GridID> <on|off|overload>. Type 'powergrid help'.");
			return;
		}

		string reason;
		ROOT_RCW_Op op = ROOT_RCW_Ops.Grid(ctx.m_Session.m_Computer, computers, ctx.m_Session.m_iPlayerId, args[0], args[1], reason);
		Confirm(ctx, op, reason);
	}
}

class ROOT_RCW_Cmd_Netscan : ROOT_RCW_ToolCommand
{
	override string GetName() { return "netscan"; }
	override string GetDescription() { return "Scan the local network"; }
	override string GetManual() { return ROOT_RCW_Manuals.Get("netscan"); }

	override protected void Exec(ROOT_AER_ShellContext ctx, array<string> args, array<ROOT_AER_ComputerComponent> computers)
	{
		ctx.Out("Scanning network...");
		ctx.Hold();
		ROOT_RCW_NetscanJob job = new ROOT_RCW_NetscanJob();
		job.m_Ctx = ctx;
		job.m_bSave = !args.IsEmpty() && ROOT_AER_Util.Lower(args[0]) == "export";
		job.Schedule(2000);
	}
}

//! Prints the netscan result 2 s after the command (context kept alive by the job).
class ROOT_RCW_NetscanJob : ROOT_AER_Job
{
	ref ROOT_AER_ShellContext m_Ctx;
	bool m_bSave;

	//------------------------------------------------------------------------------------------------
	override void Run()
	{
		if (!ROOT_RCW_ToolCommand.Alive(m_Ctx))
			return;

		array<string> lines = {};
		ROOT_RCW_Listing.Netscan(m_Ctx.m_Exec, lines);
		foreach (string l : lines)
		{
			m_Ctx.Out(l);
		}

		if (m_bSave)
		{
			string err;
			ROOT_AER_Filesystem fs = m_Ctx.Fs();
			if (fs && !fs.Exists("/Files"))
				fs.CreateDir("/Files", "root", "root", 63, err, true);

			if (fs && fs.WriteFile("/Files/netscan.txt", ROOT_AER_Util.JoinFrom(lines, 0, "\n") + "\n", m_Ctx.FsUser(), false, err))
				m_Ctx.Out("Saved to /Files/netscan.txt");
			else
				m_Ctx.Err("Export failed: " + err);
		}

		m_Ctx.Release();
	}
}

class ROOT_RCW_Cmd_Download : ROOT_RCW_ToolCommand
{
	override string GetName() { return "download"; }
	override string GetDescription() { return "Download a database file"; }
	override string GetManual() { return ROOT_RCW_Manuals.Get("download"); }

	override protected void Exec(ROOT_AER_ShellContext ctx, array<string> args, array<ROOT_AER_ComputerComponent> computers)
	{
		if (args.IsEmpty())
		{
			ctx.Err("Usage: download <DatabaseID>. Type 'download help'.");
			return;
		}

		string reason;
		ROOT_RCW_Device d = ROOT_RCW_Access.Resolve(computers, ROOT_RCW_EType.DATABASE, args[0], reason);
		if (!d)
		{
			ctx.Err(reason);
			return;
		}

		int bytes;
		float secs = ROOT_RCW_Database.Duration(d, ctx.m_Exec, bytes);
		ctx.Out(string.Format("Downloading %1 (%2), about %3 s...", ROOT_RCW_Database.FileName(d), ROOT_AER_Util.FormatSize(bytes), Math.Ceil(secs)));
		ctx.Hold();
		ROOT_RCW_DownloadJob job = new ROOT_RCW_DownloadJob();
		job.m_Ctx = ctx;
		job.m_sKey = d.Key();
		job.m_iBytes = bytes;
		job.m_iSteps = Math.Clamp(Math.Ceil(secs), 1, 20);
		job.m_fStepMs = secs * 1000 / job.m_iSteps;
		job.Schedule(0);
	}
}

//! Download progress bar, then the file write (context kept alive by the job).
class ROOT_RCW_DownloadJob : ROOT_AER_Job
{
	ref ROOT_AER_ShellContext m_Ctx;
	string m_sKey;
	int m_iBytes;
	int m_iSteps;
	int m_iDone;
	float m_fStepMs;

	//------------------------------------------------------------------------------------------------
	override void Run()
	{
		if (!ROOT_RCW_ToolCommand.Alive(m_Ctx))
			return;

		if (m_iDone < m_iSteps)
		{
			int pct = m_iDone * 100 / m_iSteps;
			int bars = m_iDone * 20 / m_iSteps;
			m_Ctx.Out("[" + ROOT_AER_Util.Repeat("#", bars) + ROOT_AER_Util.Repeat(".", 20 - bars) + "] " + pct.ToString() + "%");
			m_iDone++;
			Schedule(m_fStepMs);
			return;
		}

		ROOT_RCW_Device d = ROOT_RCW_Registry.Get().FindKey(m_sKey);
		string reason = "Error: database removed.";
		string path;
		if (d)
			path = ROOT_RCW_Database.Write(d, m_Ctx.m_Exec, m_Ctx.FsUser(), m_iBytes, m_Ctx.m_Session.m_iPlayerId, reason);

		if (path.IsEmpty())
			m_Ctx.Err(reason);
		else
			m_Ctx.Out("[####################] 100%. Saved to " + path);

		m_Ctx.Release();
	}
}

class ROOT_RCW_Cmd_HackSsh : ROOT_RCW_ToolCommand
{
	override string GetName() { return "hackssh"; }
	override string GetDescription() { return "Remote Access: use a remote computer's device access"; }
	override string GetManual() { return ROOT_RCW_Manuals.Get("hackssh"); }

	override protected void Exec(ROOT_AER_ShellContext ctx, array<string> args, array<ROOT_AER_ComputerComponent> computers)
	{
		ROOT_AER_ComputerComponent op = ctx.m_Session.m_Computer;
		if (args.IsEmpty() || args[0] == "status")
		{
			ctx.Out(ROOT_RCW_HackSsh.Status(op));
			return;
		}

		if (args[0] == "exit" || args[0] == "disconnect")
		{
			Print(ctx, ROOT_RCW_HackSsh.Disconnect(op));
			return;
		}

		int at = args[0].IndexOf("@");
		if (at < 1 || args.Count() < 2)
		{
			ctx.Err("Usage: hackssh <user@host> <password>");
			return;
		}

		string user = args[0].Substring(0, at);
		string host = args[0].Substring(at + 1, args[0].Length() - at - 1);
		ctx.Out("Connecting to " + host + "...");
		Print(ctx, ROOT_RCW_HackSsh.Connect(op, host, user, args[1]));
	}
}
