//! Remote Access: connects this laptop's device access to a remote laptop (hackssh).
class ROOT_RCW_AppRemoteAccess : ROOT_AER_App
{
	protected static const int ID_HOST = 1;
	protected static const int ID_USER = 2;
	protected static const int ID_PASS = 3;
	protected static const int ID_CONNECT = 4;
	protected static const int ID_DISCONNECT = 5;
	protected static const int ID_STATUS = 6;

	protected EditBoxWidget m_wHost;
	protected EditBoxWidget m_wUser;
	protected EditBoxWidget m_wPass;
	protected string m_sHost;
	protected string m_sUser = "root";
	protected string m_sPass;
	protected string m_sState = "Not connected.";

	override string GetTitle() { return "Remote Access"; }
	override string GetIcon() { return "network"; }
	override vector GetSize() { return Vector(520, 330, 0); }

	//------------------------------------------------------------------------------------------------
	override void Build()
	{
		float w = Width();
		float y = Heading(16, 12, w - 32, "Remote Access");
		Label(16, y + 4, 120, 20, "Host (IP or name)", 14);
		m_wHost = Field(150, y, w - 166, m_sHost, ID_HOST);
		y += 36;
		Label(16, y + 4, 120, 20, "User", 14);
		m_wUser = Field(150, y, w - 166, m_sUser, ID_USER);
		y += 36;
		Label(16, y + 4, 120, 20, "Password", 14);
		m_wPass = Field(150, y, w - 166, m_sPass, ID_PASS, true);
		y += 46;
		MainBtn(16, y, 120, 28, "Connect", ID_CONNECT);
		Btn(144, y, 120, 28, "Disconnect", ID_DISCONNECT);
		Btn(272, y, 100, 28, "Status", ID_STATUS);
		y += 44;
		Label(16, y, w - 32, 60, m_sState, 14, false, true);
		Request1("rcw_hack", "status");
	}

	//------------------------------------------------------------------------------------------------
	override bool OnUiChange(Widget w, int id, bool finished)
	{
		if (id == ID_HOST && m_wHost) m_sHost = m_wHost.GetText();
		else if (id == ID_USER && m_wUser) m_sUser = m_wUser.GetText();
		else if (id == ID_PASS && m_wPass) m_sPass = m_wPass.GetText();
		else return false;

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnUiClick(Widget w, int id, int button)
	{
		switch (id)
		{
			case ID_CONNECT:
			{
				array<string> args = {"connect", m_sHost, m_sUser, m_sPass};
				m_sState = "Connecting...";
				Redraw();
				Request("rcw_hack", args);
				return true;
			}

			case ID_DISCONNECT: Request1("rcw_hack", "disconnect"); return true;
			case ID_STATUS: Request1("rcw_hack", "status"); return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	override void OnGuiReply(string cmd, bool ok, array<string> payload)
	{
		if (cmd != "rcw_hack")
		{
			super.OnGuiReply(cmd, ok, payload);
			return;
		}

		m_sState = Arg(payload, 0);
		Redraw();
	}
}

//! Cipher tool: encrypts or decrypts text with the AER ciphers (runs locally).
class ROOT_RCW_AppCipher : ROOT_AER_App
{
	protected static const int ID_ALGO = 1;
	protected static const int ID_KEY = 2;
	protected static const int ID_TEXT = 3;
	protected static const int ID_ENC = 4;
	protected static const int ID_DEC = 5;
	protected static const int ID_PREV = 6;
	protected static const int ID_NEXT = 7;

	protected int m_iAlgo = 1;
	protected string m_sKey;
	protected string m_sText;
	protected string m_sResult;
	protected EditBoxWidget m_wKey;
	protected MultilineEditBoxWidget m_wText;

	override string GetTitle() { return "Cipher"; }
	override string GetIcon() { return "lock"; }
	override vector GetSize() { return Vector(620, 470, 0); }

	//------------------------------------------------------------------------------------------------
	override void Build()
	{
		float w = Width();
		float h = Height();
		Btn(16, 12, 30, 26, "<", ID_PREV);
		Label(54, 16, 220, 20, ROOT_AER_Encryption.Label(m_iAlgo), 15);
		Btn(280, 12, 30, 26, ">", ID_NEXT);
		Label(326, 16, 40, 20, "Key", 14);
		m_wKey = Field(366, 12, w - 382, m_sKey, ID_KEY);
		ROOT_AER_UI.Placeholder(m_wKey, GetContent(), 370, 14, w - 392, ROOT_AER_Encryption.KeyHint(m_iAlgo));
		ROOT_AER_UI.Box(GetContent(), 16, 50, w - 32, 150, ROOT_AER_Theme.Field());
		m_wText = ROOT_AER_UI.MultiEdit(GetContent(), 20, 54, w - 40, 142, m_sText, ID_TEXT, this);
		MainBtn(16, 210, 120, 28, "Encrypt", ID_ENC);
		Btn(144, 210, 120, 28, "Decrypt", ID_DEC);
		ROOT_AER_UI.Box(GetContent(), 16, 250, w - 32, h - 266, ROOT_AER_Theme.Field());
		ROOT_AER_UI.Text(GetContent(), 22, 256, w - 44, h - 278, m_sResult, 14, ROOT_AER_Theme.Text(), true, true);
	}

	//------------------------------------------------------------------------------------------------
	override bool OnUiChange(Widget w, int id, bool finished)
	{
		if (id == ID_KEY && m_wKey)
			m_sKey = m_wKey.GetText();
		else if (id == ID_TEXT && m_wText)
			m_sText = m_wText.GetText();
		else
			return false;

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnUiClick(Widget w, int id, int button)
	{
		switch (id)
		{
			case ID_PREV:
			case ID_NEXT:
			{
				int step = 1;
				if (id == ID_PREV)
					step = -1;

				m_iAlgo += step;
				if (m_iAlgo < 1)
					m_iAlgo = ROOT_AER_Encryption.COUNT - 1;

				if (m_iAlgo >= ROOT_AER_Encryption.COUNT)
					m_iAlgo = 1;

				Redraw();
				return true;
			}

			case ID_ENC:
			case ID_DEC:
			{
				string key = m_sKey;
				if (key.IsEmpty())
					key = ROOT_AER_Encryption.DefaultKey(m_iAlgo);

				string err = ROOT_AER_Encryption.CheckKey(m_iAlgo, key);
				if (!err.IsEmpty())
					m_sResult = err;
				else
					m_sResult = ROOT_AER_Encryption.Apply(m_iAlgo, m_sText, key, id == ID_DEC);

				Redraw();
				return true;
			}
		}

		return false;
	}
}
