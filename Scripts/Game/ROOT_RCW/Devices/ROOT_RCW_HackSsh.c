//! Server: Remote Access (hackssh). The operator laptop takes over a remote laptop's device access: every device
//! the target can reach becomes reachable from the operator (terminal and desktop). Gates follow AER ssh: route,
//! power, remote access enabled, credentials of the target. The target's own user is not locked out.
//! Attempts are written to the target's /var/log/auth.log.
class ROOT_RCW_HackSsh
{
	//------------------------------------------------------------------------------------------------
	static ROOT_AER_ComputerComponent Find(string host)
	{
		ROOT_AER_NetworkSystem ns = ROOT_AER_NetworkSystem.Get();
		ROOT_AER_NetworkComponent n = ns.Resolve(host);
		if (!n)
			n = ns.ResolveHost(host);

		if (!n)
			return null;

		return ROOT_AER_ComputerComponent.Of(n.GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	//! Route and power checks (also used by the 10 s sweep).
	static bool CanStay(ROOT_AER_ComputerComponent op, ROOT_AER_ComputerComponent target, out string reason)
	{
		if (!ROOT_RCW_SettingsManager.Get().m_bHackSshEnabled)
		{
			reason = "Remote Access is disabled.";
			return false;
		}

		if (!op || !target || !target.IsRunning())
		{
			reason = "Host is down.";
			return false;
		}

		ROOT_AER_NetworkComponent from = op.GetNetwork();
		ROOT_AER_NetworkComponent to = target.GetNetwork();
		if (!from || !to || from.GetAddress().IsEmpty())
		{
			reason = "Network is unreachable.";
			return false;
		}

		return ROOT_AER_NetworkSystem.Get().SshAllowed(from, to, reason);
	}

	//------------------------------------------------------------------------------------------------
	//! Returns the result text; starts with "Error" on failure.
	static string Connect(ROOT_AER_ComputerComponent op, string host, string user, string password)
	{
		ROOT_AER_ComputerComponent target = Find(host);
		if (!target || target == op)
			return string.Format("Error: connect to host %1: No route to host", host);

		string reason;
		if (!CanStay(op, target, reason))
			return "Error: " + reason;

		string from = op.GetNetwork().GetAddress();
		if ((user == "root" && !target.AllowsRootLogin()) || !target.HasUser(user) || !target.CheckPassword(user, password))
		{
			ROOT_AER_Shell.WriteLog(target, "/var/log/auth.log", string.Format("hackssh: failed login for '%1' from %2", user, from));
			return "Error: permission denied";
		}

		float cost = ROOT_RCW_SettingsManager.Get().m_fHackSshCost;
		if (!ROOT_RCW_Power.Has(op, cost))
			return "Error: insufficient power.";

		ROOT_RCW_Power.Consume(op, cost);
		ROOT_RCW_Registry.Get().SetHackTarget(op, target);
		ROOT_AER_Shell.WriteLog(target, "/var/log/auth.log", string.Format("hackssh: user '%1' connected from %2", user, from));
		return string.Format("Connected to %1 (%2) as %3. Its devices are now reachable.", target.GetHostname(), target.GetNetwork().GetAddress(), user);
	}

	//------------------------------------------------------------------------------------------------
	static string Disconnect(ROOT_AER_ComputerComponent op)
	{
		ROOT_AER_ComputerComponent t = ROOT_RCW_Registry.Get().GetHackTarget(op);
		if (!t)
			return "Error: no Remote Access session.";

		ROOT_RCW_Registry.Get().SetHackTarget(op, null);
		return "Disconnected from " + t.GetHostname() + ".";
	}

	//------------------------------------------------------------------------------------------------
	static string Status(ROOT_AER_ComputerComponent op)
	{
		ROOT_AER_ComputerComponent t = ROOT_RCW_Registry.Get().GetHackTarget(op);
		if (!t)
			return "Not connected.";

		string ip;
		if (t.GetNetwork())
			ip = t.GetNetwork().GetAddress();

		return string.Format("Connected to %1 (%2).", t.GetHostname(), ip);
	}
}
