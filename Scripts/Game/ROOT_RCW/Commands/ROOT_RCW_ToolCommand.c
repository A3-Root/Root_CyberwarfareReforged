//! Base of the hacking tool programs. Needs the tools on a session computer; "help" / "-h" prints the manual.
class ROOT_RCW_ToolCommand : ROOT_AER_Command
{
	//------------------------------------------------------------------------------------------------
	override string GetPath()
	{
		return ROOT_RCW_SettingsManager.Get().m_sDefaultToolsPath + "/" + GetName();
	}

	//------------------------------------------------------------------------------------------------
	override void Run(ROOT_AER_ShellContext ctx, array<string> args)
	{
		if (!args.IsEmpty() && (args[0] == "help" || args[0] == "-h" || args[0] == "--help"))
		{
			ctx.Out(GetManual());
			return;
		}

		array<ROOT_AER_ComputerComponent> computers = {};
		ROOT_RCW_Registry.SessionComputers(ctx.m_Exec, ctx.m_Session.m_Computer, computers);
		if (!ROOT_RCW_Access.HasTools(computers))
		{
			ctx.Err(GetName() + ": hacking tools not available on this computer");
			return;
		}

		ROOT_RCW_Registry.Get().TouchHack(ctx.m_Session.m_Computer);
		Exec(ctx, args, computers);
	}

	//------------------------------------------------------------------------------------------------
	protected void Exec(ROOT_AER_ShellContext ctx, array<string> args, array<ROOT_AER_ComputerComponent> computers)
	{
	}

	//------------------------------------------------------------------------------------------------
	protected static string A(array<string> args, int i)
	{
		if (i < args.Count())
			return args[i];

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Asks y/n for an operation, runs it on "y".
	protected static void Confirm(ROOT_AER_ShellContext ctx, ROOT_RCW_Op op, string reason)
	{
		if (!op)
		{
			if (reason.StartsWith("Error"))
				ctx.Err(reason);
			else
				ctx.Out(reason);

			return;
		}

		if (op.m_fCost <= 0)
		{
			Print(ctx, op.Execute());
			return;
		}

		ROOT_AER_TerminalState t = ctx.m_Term;
		ROOT_RCW_ConfirmPrompt p = new ROOT_RCW_ConfirmPrompt();
		p.m_Op = op;
		t.m_Prompt = p;
		t.m_sPromptText = op.Question();
		t.m_bPromptHidden = false;
		t.m_eInput = ROOT_AER_ETermInput.PROMPT;
	}

	//------------------------------------------------------------------------------------------------
	//! Delayed output may continue: session open, command not cancelled, executing computer present.
	//! Otherwise frees the terminal.
	static bool Alive(ROOT_AER_ShellContext ctx)
	{
		if (!ctx)
			return false;

		if (ctx.m_Session && ctx.m_Session.IsUsable() && ctx.m_Term && !ctx.IsCancelled() && ctx.m_Exec && ctx.m_Exec.GetFilesystem())
			return true;

		if (ctx.m_Term)
			ctx.m_Term.m_bBusy = false;

		return false;
	}

	//------------------------------------------------------------------------------------------------
	static void Print(ROOT_AER_ShellContext ctx, string text)
	{
		array<string> lines = {};
		text.Split("\n", lines, false);
		foreach (string l : lines)
		{
			if (l.StartsWith("Error"))
				ctx.Err(l);
			else
				ctx.Out(l);
		}
	}
}

//! y/n answer to a tool operation.
class ROOT_RCW_ConfirmPrompt : ROOT_AER_PromptHandler
{
	ref ROOT_RCW_Op m_Op;

	//------------------------------------------------------------------------------------------------
	override bool OnInput(ROOT_AER_ShellContext ctx, string input)
	{
		string a = ROOT_AER_Util.Lower(input.Trim());
		if (a != "y" && a != "yes")
		{
			ctx.Out("Operation cancelled.");
			return true;
		}

		ROOT_RCW_ToolCommand.Print(ctx, m_Op.Execute());
		return true;
	}
}

//! Registers the tool programs with every new AER command registry (each mission).
modded class ROOT_AER_CommandRegistry
{
	//------------------------------------------------------------------------------------------------
	override protected void RegisterBuiltins()
	{
		super.RegisterBuiltins();
		Register(new ROOT_RCW_Cmd_Guide());
		Register(new ROOT_RCW_Cmd_Devices());
		Register(new ROOT_RCW_Cmd_Door());
		Register(new ROOT_RCW_Cmd_Light());
		Register(new ROOT_RCW_Cmd_ChangeDrone());
		Register(new ROOT_RCW_Cmd_DisableDrone());
		Register(new ROOT_RCW_Cmd_Download());
		Register(new ROOT_RCW_Cmd_Custom());
		Register(new ROOT_RCW_Cmd_GpsTrack());
		Register(new ROOT_RCW_Cmd_Vehicle());
		Register(new ROOT_RCW_Cmd_PowerGrid());
		Register(new ROOT_RCW_Cmd_Netscan());
		Register(new ROOT_RCW_Cmd_HackSsh());
	}
}
