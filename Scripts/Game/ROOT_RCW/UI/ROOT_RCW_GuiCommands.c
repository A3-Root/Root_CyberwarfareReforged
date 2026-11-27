//! Server: desktop requests of the Cyber Warfare apps.
//! rcw_list [type]                                   -> tools flag, rows (JoinSub of ROOT_RCW_Listing.Row)
//! rcw_act [type, id, action, value, door, confirmed] -> "confirm", question | "done", result
//! rcw_byid [type, code]                              -> result text (a granting code adds the device to the list)
//! rcw_download [id]                                  -> "wait", seconds, then "done", path
//! rcw_netscan                                        -> lines
//! rcw_hack [connect host user password | disconnect | status] -> result text
class ROOT_RCW_GuiCommands : ROOT_AER_GuiCommand
{
	//------------------------------------------------------------------------------------------------
	static void RegisterAll()
	{
		array<string> cmds = {"rcw_list", "rcw_act", "rcw_byid", "rcw_download", "rcw_netscan", "rcw_hack"};
		foreach (string c : cmds)
		{
			ROOT_AER_API.RegisterGuiCommand(c, new ROOT_RCW_GuiCommands());
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static string A(array<string> f, int i)
	{
		if (i < f.Count())
			return f[i];

		return "";
	}

	//------------------------------------------------------------------------------------------------
	protected static void Computers(ROOT_AER_Session s, notnull array<ROOT_AER_ComputerComponent> computers)
	{
		ROOT_RCW_Registry.SessionComputers(s.m_Computer, s.m_Computer, computers);
		if (s.m_GuiSshTarget && !computers.Contains(s.m_GuiSshTarget))
			computers.Insert(s.m_GuiSshTarget);
	}

	//------------------------------------------------------------------------------------------------
	override void Handle(ROOT_AER_Session session, string rid, string cmd, array<string> fields, string user)
	{
		if (!session || !session.m_Computer || !fields)
			return;

		array<ROOT_AER_ComputerComponent> computers = {};
		Computers(session, computers);
		if (cmd != "rcw_hack" && !ROOT_RCW_Access.HasTools(computers))
		{
			ROOT_AER_GuiRouter.Msg(session, rid, false, cmd, "Hacking tools are not installed on this computer.");
			return;
		}

		ROOT_RCW_Registry.Get().TouchHack(session.m_Computer);
		switch (cmd)
		{
			case "rcw_list": List(session, rid, cmd, fields, computers); return;
			case "rcw_act": Act(session, rid, cmd, fields, computers); return;
			case "rcw_byid": ById(session, rid, cmd, fields, computers); return;
			case "rcw_download": Download(session, rid, cmd, fields, computers, user); return;
			case "rcw_netscan": Netscan(session, rid, cmd); return;
			case "rcw_hack": Hack(session, rid, cmd, fields); return;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void List(ROOT_AER_Session session, string rid, string cmd, array<string> fields, array<ROOT_AER_ComputerComponent> computers)
	{
		array<ROOT_RCW_Device> list = {};
		ROOT_RCW_Access.Accessible(computers, A(fields, 0).ToInt(), list);
		array<string> payload = {};
		foreach (ROOT_RCW_Device dev : list)
		{
			array<string> row = {};
			ROOT_RCW_Listing.Row(dev, row);
			payload.Insert(ROOT_AER_Codec.JoinSub(row));
		}

		ROOT_AER_GuiRouter.Reply(session, rid, true, cmd, payload);
	}

	//------------------------------------------------------------------------------------------------
	protected void Act(ROOT_AER_Session session, string rid, string cmd, array<string> fields, array<ROOT_AER_ComputerComponent> computers)
	{
		string reason;
		ROOT_RCW_Op op = Build(session.m_Computer, computers, session.m_iPlayerId, A(fields, 0).ToInt(), A(fields, 1), A(fields, 2), A(fields, 3), A(fields, 4), reason);
		if (!op)
		{
			ROOT_AER_GuiRouter.Msg(session, rid, false, cmd, reason);
			return;
		}

		if (op.m_fCost > 0 && A(fields, 5) != "1")
		{
			array<string> ask = {"confirm", op.Question()};
			ROOT_AER_GuiRouter.Reply(session, rid, true, cmd, ask);
			return;
		}

		string res = op.Execute();
		array<string> done = {"done", res};
		ROOT_AER_GuiRouter.Reply(session, rid, !res.StartsWith("Error"), cmd, done);
	}

	//------------------------------------------------------------------------------------------------
	protected void ById(ROOT_AER_Session session, string rid, string cmd, array<string> fields, array<ROOT_AER_ComputerComponent> computers)
	{
		string reason;
		ROOT_RCW_Device dev = ROOT_RCW_Access.Resolve(computers, A(fields, 0).ToInt(), A(fields, 1), reason);
		if (!dev)
		{
			ROOT_AER_GuiRouter.Msg(session, rid, false, cmd, reason);
			return;
		}

		ROOT_AER_GuiRouter.Msg(session, rid, true, cmd, string.Format("%1 #%2 (%3) added to the list.", ROOT_RCW_Type.Label(dev.m_iType), dev.m_iId, dev.m_sName));
	}

	//------------------------------------------------------------------------------------------------
	protected void Download(ROOT_AER_Session session, string rid, string cmd, array<string> fields, array<ROOT_AER_ComputerComponent> computers, string user)
	{
		string reason;
		ROOT_RCW_Device dev = ROOT_RCW_Access.Resolve(computers, ROOT_RCW_EType.DATABASE, A(fields, 0), reason);
		if (!dev)
		{
			ROOT_AER_GuiRouter.Msg(session, rid, false, cmd, reason);
			return;
		}

		int bytes;
		float secs = ROOT_RCW_Database.Duration(dev, session.m_Computer, bytes);
		array<string> wait = {"wait", secs.ToString()};
		ROOT_AER_GuiRouter.Reply(session, rid, true, cmd, wait);
		GetGame().GetCallqueue().CallLater(FinishDownload, secs * 1000, false, session, rid, dev.Key(), user, bytes);
	}

	//------------------------------------------------------------------------------------------------
	protected void Netscan(ROOT_AER_Session session, string rid, string cmd)
	{
		array<string> lines = {};
		ROOT_RCW_Listing.Netscan(session.m_Computer, lines);
		ROOT_AER_GuiRouter.Reply(session, rid, true, cmd, lines);
	}

	//------------------------------------------------------------------------------------------------
	protected void Hack(ROOT_AER_Session session, string rid, string cmd, array<string> fields)
	{
		string res;
		string sub = A(fields, 0);
		if (sub == "connect")
			res = ROOT_RCW_HackSsh.Connect(session.m_Computer, A(fields, 1), A(fields, 2), A(fields, 3));
		else if (sub == "disconnect")
			res = ROOT_RCW_HackSsh.Disconnect(session.m_Computer);
		else
			res = ROOT_RCW_HackSsh.Status(session.m_Computer);

		ROOT_AER_GuiRouter.Msg(session, rid, !res.StartsWith("Error"), cmd, res);
	}

	//------------------------------------------------------------------------------------------------
	protected void FinishDownload(ROOT_AER_Session session, string rid, string key, string user, int bytes)
	{
		if (!session || !session.IsUsable())
			return;

		ROOT_RCW_Device d = ROOT_RCW_Registry.Get().FindKey(key);
		string reason;
		string path;
		if (d)
			path = ROOT_RCW_Database.Write(d, session.m_Computer, session.m_Computer.FsUser(user), bytes, session.m_iPlayerId, reason);

		if (path.IsEmpty())
		{
			ROOT_AER_GuiRouter.Msg(session, rid, false, "rcw_download", reason);
			return;
		}

		array<string> done = {"done", path};
		ROOT_AER_GuiRouter.Reply(session, rid, true, "rcw_download", done);
	}

	//------------------------------------------------------------------------------------------------
	static ROOT_RCW_Op Build(ROOT_AER_ComputerComponent op, notnull array<ROOT_AER_ComputerComponent> computers, int playerId, int type, string id, string action, string value, string door, out string reason)
	{
		switch (type)
		{
			case ROOT_RCW_EType.DOOR: return ROOT_RCW_Ops.Door(op, computers, playerId, id, door, action, reason);
			case ROOT_RCW_EType.LIGHT: return ROOT_RCW_Ops.Light(op, computers, playerId, id, action, reason);
			case ROOT_RCW_EType.DRONE: return ROOT_RCW_Ops.Drone(op, computers, playerId, id, action == "disable", value, reason);
			case ROOT_RCW_EType.CUSTOM: return ROOT_RCW_Ops.Custom(op, computers, playerId, id, action, reason);
			case ROOT_RCW_EType.GPS: return ROOT_RCW_Ops.Gps(op, computers, playerId, id, reason);
			case ROOT_RCW_EType.VEHICLE: return ROOT_RCW_Ops.Vehicle(op, computers, playerId, id, action, value, reason);
			case ROOT_RCW_EType.POWERGRID: return ROOT_RCW_Ops.Grid(op, computers, playerId, id, action, reason);
		}

		reason = "Error: unknown device type.";
		return null;
	}
}
