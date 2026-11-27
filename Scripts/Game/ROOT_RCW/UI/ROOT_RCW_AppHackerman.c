//! Hackerman: device lists per category with the actions of the terminal tools, "By identifier", network scan
//! and a GPS view of the tracked markers. Costed actions ask Yes / No first. Lists refresh every 2 s.
class ROOT_RCW_AppHackerman : ROOT_AER_App
{
	protected static const int ID_CAT = 100;		//!< + type; ID_CAT + 20 = network scan
	protected static const int ID_ACT = 200;		//!< + action index
	protected static const int ID_BYID = 300;
	protected static const int ID_CODE = 301;
	protected static const int ID_DOOR = 302;
	protected static const int ID_VALUE = 303;
	protected static const int ID_YES = 304;
	protected static const int ID_NO = 305;
	protected static const int ID_LIST = 1;
	protected static const int NETSCAN = 20;
	protected static const float SIDE = 150;

	protected static float s_fLastIntro = -1000;

	protected int m_iType = ROOT_RCW_EType.DOOR;
	protected ref array<ref array<string>> m_aRows = {};
	protected ref array<string> m_aActions = {};
	protected ref array<string> m_aScan = {};
	protected ROOT_AER_ListView m_List;
	protected EditBoxWidget m_wCode;
	protected EditBoxWidget m_wDoor;
	protected EditBoxWidget m_wValue;
	protected string m_sDoor = "a";
	protected string m_sValue = "50";
	protected string m_sCode;
	protected string m_sQuestion;
	protected ref array<string> m_aPending = {};	//!< rcw_act args waiting for Yes
	protected string m_sSelected;					//!< Selected device id
	protected float m_fTimer;
	protected float m_fIntro;

	//------------------------------------------------------------------------------------------------
	override string GetTitle()
	{
		return "Hackerman";
	}

	//------------------------------------------------------------------------------------------------
	override string GetIcon()
	{
		return "terminal";
	}

	//------------------------------------------------------------------------------------------------
	override vector GetSize()
	{
		return Vector(860, 560, 0);
	}

	//------------------------------------------------------------------------------------------------
	override void Build()
	{
		ROOT_RCW_Settings s = ROOT_RCW_SettingsManager.Get();
		float now = GetGame().GetWorld().GetWorldTime() / 1000.0;
		if (m_fIntro <= 0 && s.m_bIntroEnabled && now - s_fLastIntro > s.m_fIntroCooldown)
		{
			s_fLastIntro = now;
			m_fIntro = 3;
		}

		if (m_fIntro > 0)
		{
			BuildIntro();
			return;
		}

		float w = Width();
		float h = Height();
		ROOT_AER_UI.Rect(GetContent(), 0, 0, SIDE, h, ROOT_AER_Theme.Sidebar());
		float y = 10;
		for (int t = ROOT_RCW_EType.DOOR; t <= ROOT_RCW_EType.POWERGRID; t++)
		{
			SideBtn(y, ROOT_RCW_Type.Label(t), ID_CAT + t, t == m_iType);
			y += 34;
		}

		SideBtn(y + 10, "Network scan", ID_CAT + NETSCAN, m_iType == NETSCAN);
		float x = SIDE + 10;
		float cw = w - SIDE - 20;
		if (m_iType == NETSCAN)
		{
			MainBtn(x, 10, 120, 28, "Scan", ID_ACT);
			float ly = 50;
			foreach (string line : m_aScan)
			{
				Label(x, ly, cw, 20, line, 14, true);
				ly += 22;
			}

			return;
		}

		Label(x, 14, 100, 20, ROOT_RCW_Type.Label(m_iType), 16);
		m_wCode = Field(w - 330, 10, 200, m_sCode, ID_CODE);
		ROOT_AER_UI.Placeholder(m_wCode, GetContent(), w - 326, 12, 190, "Identifier code");
		Btn(w - 122, 10, 112, 26, "By identifier", ID_BYID);
		float bottom = 96;
		if (!m_sQuestion.IsEmpty())
			bottom += 40;

		m_List = List(ID_LIST, x, 46, cw, h - 46 - bottom);
		array<string> heads = {"ID", "Name", "Status", "Grid", "Identifier"};
		array<float> widths = {70, cw * 0.3, cw * 0.32, 90, 100};
		m_List.SetColumns(heads, widths);
		m_List.m_sEmpty = "No accessible devices. Use 'By identifier' with a code.";
		foreach (array<string> r : m_aRows)
		{
			array<string> cells = {Arg(r, 0), Arg(r, 1), Arg(r, 2), Arg(r, 3), Arg(r, 4)};
			m_List.AddRow(cells);
		}

		foreach (int i, array<string> r2 : m_aRows)
		{
			if (Arg(r2, 0) == m_sSelected)
				m_List.m_iSelected = i;
		}

		m_List.Render();
		BuildActions(x, h - bottom + 8, cw);
		if (!m_sQuestion.IsEmpty())
		{
			float qy = h - 40;
			ROOT_AER_UI.Rect(GetContent(), x, qy, cw, 34, ROOT_AER_Theme.Panel());
			ROOT_AER_UI.Text(GetContent(), x + 8, qy + 4, cw - 190, 28, m_sQuestion, 13, ROOT_AER_Theme.Text(), false, true);
			MainBtn(x + cw - 176, qy + 4, 80, 26, "Yes", ID_YES);
			Btn(x + cw - 88, qy + 4, 80, 26, "No", ID_NO);
		}

		if (m_iType == ROOT_RCW_EType.GPS)
			BuildGps(x + cw * 0.55, 46, cw * 0.45, h - 46 - bottom);
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildIntro()
	{
		float w = Width();
		float h = Height();
		ROOT_AER_UI.Rect(GetContent(), 0, 0, w, h, ROOT_AER_UI.Rgb(0, 0, 0));
		ResourceName video = ROOT_RCW_SettingsManager.Get().m_sIntroVideo;
		if (!video.IsEmpty() && ROOT_AER_WebMedia.CreateVideo(GetContent(), 0, 0, w, h, video, false))
			return;

		Color green = ROOT_AER_UI.Rgb(0.2, 1, 0.3);
		ROOT_AER_UI.Text(GetContent(), 0, h * 0.35, w, 60, "H A C K E R M A N", 44, green, true, false, 1);
		ROOT_AER_UI.Text(GetContent(), 0, h * 0.35 + 70, w, 24, "Cyber warfare toolkit loading...", 16, green, true, false, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void SideBtn(float y, string text, int id, bool active)
	{
		if (active)
			MainBtn(8, y, SIDE - 16, 28, text, id);
		else
			Btn(8, y, SIDE - 16, 28, text, id);
	}

	//------------------------------------------------------------------------------------------------
	//! Action buttons of the category; m_aActions[i] = "action|needsValue".
	protected void BuildActions(float x, float y, float w)
	{
		m_aActions.Clear();
		array<string> labels = {};
		switch (m_iType)
		{
			case ROOT_RCW_EType.DOOR:
			{
				Label(x, y + 4, 40, 20, "Door", 14);
				m_wDoor = Field(x + 44, y, 50, m_sDoor, ID_DOOR);
				x += 104;
				w -= 104;
				Add(labels, "open", "Open");
				Add(labels, "close", "Close");
				Add(labels, "lock", "Lock");
				Add(labels, "unlock", "Unlock");
				Add(labels, "lockopen", "Lock open");
				Add(labels, "lockclosed", "Lock closed");
				break;
			}

			case ROOT_RCW_EType.LIGHT:
			{
				Add(labels, "on", "On");
				Add(labels, "off", "Off");
				Add(labels, "allon", "All on");
				Add(labels, "alloff", "All off");
				break;
			}

			case ROOT_RCW_EType.DRONE:
			{
				Add(labels, "west", "To west");
				Add(labels, "east", "To east");
				Add(labels, "guer", "To guer");
				Add(labels, "civ", "To civ");
				Add(labels, "disable", "Disable");
				break;
			}

			case ROOT_RCW_EType.VEHICLE:
			{
				Label(x, y + 4, 44, 20, "Value", 14);
				m_wValue = Field(x + 48, y, 60, m_sValue, ID_VALUE);
				x += 118;
				w -= 118;
				Add(labels, "battery", "Fuel %");
				Add(labels, "speed", "Speed");
				Add(labels, "brakes", "Brakes");
				Add(labels, "alarm", "Alarm s");
				Add(labels, "lightson", "Lights on");
				Add(labels, "lightsoff", "Lights off");
				Add(labels, "engineon", "Engine on");
				Add(labels, "engineoff", "Engine off");
				break;
			}

			case ROOT_RCW_EType.DATABASE: Add(labels, "download", "Download"); break;
			case ROOT_RCW_EType.CUSTOM:
			{
				Add(labels, "activate", "Activate");
				Add(labels, "deactivate", "Deactivate");
				break;
			}

			case ROOT_RCW_EType.GPS: Add(labels, "track", "Track"); break;
			case ROOT_RCW_EType.POWERGRID:
			{
				Add(labels, "on", "On");
				Add(labels, "off", "Off");
				Add(labels, "overload", "Overload");
				break;
			}
		}

		int perRow = Math.Max(Math.Min(labels.Count(), 6), 1);
		float bw = Math.Min((w - (perRow - 1) * 6) / perRow, 130);
		foreach (int i, string l : labels)
		{
			int col = i - (i / perRow) * perRow;
			int row = i / perRow;
			Btn(x + col * (bw + 6), y + row * 34, bw, 28, l, ID_ACT + i);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Add(notnull array<string> labels, string action, string label)
	{
		m_aActions.Insert(action);
		labels.Insert(label);
	}

	//------------------------------------------------------------------------------------------------
	//! Tracked markers relative to the first one, scaled to the box.
	protected void BuildGps(float x, float y, float w, float h)
	{
		array<string> ids = {};
		array<vector> pos = {};
		array<string> texts = {};
		ROOT_RCW_Markers.Get(ids, pos, texts);
		ROOT_AER_UI.Box(GetContent(), x, y, w, h, ROOT_AER_UI.Rgb(0.05, 0.12, 0.07));
		if (ids.IsEmpty())
		{
			ROOT_AER_UI.Text(GetContent(), x, y + h * 0.45, w, 20, "No tracked markers. Select a tracker and press Track.", 13, ROOT_AER_UI.Rgb(0.4, 0.9, 0.5), false, true, 1);
			return;
		}

		float minX = 1000000000;
		float maxX = -1000000000;
		float minZ = 1000000000;
		float maxZ = -1000000000;
		foreach (vector p : pos)
		{
			minX = Math.Min(minX, p[0]);
			maxX = Math.Max(maxX, p[0]);
			minZ = Math.Min(minZ, p[2]);
			maxZ = Math.Max(maxZ, p[2]);
		}

		float span = Math.Max(Math.Max(maxX - minX, maxZ - minZ), 200);
		float cx = (minX + maxX) * 0.5;
		float cz = (minZ + maxZ) * 0.5;
		foreach (int i, vector p2 : pos)
		{
			float px = x + w * 0.5 + (p2[0] - cx) / span * (w - 40);
			float pz = y + h * 0.5 - (p2[2] - cz) / span * (h - 40);
			ROOT_AER_UI.Rect(GetContent(), px - 4, pz - 4, 8, 8, ROOT_AER_UI.Rgb(1, 0.3, 0.2));
			int gx = p2[0] / 10;
			int gz = p2[2] / 10;
			ROOT_AER_UI.Text(GetContent(), px + 6, pz - 8, 200, 16, texts[i] + " " + gx.ToString() + " " + gz.ToString(), 12, ROOT_AER_UI.Rgb(0.6, 1, 0.7));
		}
	}

	//------------------------------------------------------------------------------------------------
	override void Update(float dt)
	{
		if (m_fIntro > 0)
		{
			m_fIntro -= dt;
			if (m_fIntro <= 0)
			{
				m_fIntro = -1;
				Redraw();
				Refresh();
			}

			return;
		}

		m_fTimer += dt;
		if (m_fTimer < 2 || m_iType == NETSCAN || !m_sQuestion.IsEmpty())
			return;

		m_fTimer = 0;
		Refresh();
	}

	//------------------------------------------------------------------------------------------------
	protected void Refresh()
	{
		Request1("rcw_list", m_iType.ToString());
	}

	//------------------------------------------------------------------------------------------------
	override void OnGuiReply(string cmd, bool ok, array<string> payload)
	{
		switch (cmd)
		{
			case "rcw_list":
			{
				m_aRows.Clear();
				if (!ok)
				{
					Status(Arg(payload, 0));
					Redraw();
					return;
				}

				foreach (string p : payload)
				{
					m_aRows.Insert(ROOT_AER_Codec.SplitSub(p));
				}

				Redraw();
				return;
			}

			case "rcw_act":
			{
				if (ok && Arg(payload, 0) == "confirm")
				{
					m_sQuestion = Arg(payload, 1);
					Redraw();
					return;
				}

				if (payload.Count() > 1)
					Status(Arg(payload, 1));
				else
					Status(Arg(payload, 0));

				Refresh();
				return;
			}

			case "rcw_byid":
			{
				Status(Arg(payload, 0));
				Refresh();
				return;
			}

			case "rcw_download":
			{
				if (ok && Arg(payload, 0) == "wait")
					Status(string.Format("Downloading, %1 s...", Math.Ceil(Arg(payload, 1).ToFloat())));
				else if (ok)
					Status("Saved to " + Arg(payload, 1));
				else
					Status(Arg(payload, 0));

				return;
			}

			case "rcw_netscan":
			{
				m_aScan.Copy(payload);
				Redraw();
				return;
			}
		}

		super.OnGuiReply(cmd, ok, payload);
	}

	//------------------------------------------------------------------------------------------------
	override void OnListSelect(int listId, int row)
	{
		if (row >= 0 && row < m_aRows.Count())
			m_sSelected = Arg(m_aRows[row], 0);
	}

	//------------------------------------------------------------------------------------------------
	override bool OnUiClick(Widget w, int id, int button)
	{
		if (id >= ID_CAT && id <= ID_CAT + NETSCAN)
		{
			m_iType = id - ID_CAT;
			m_aRows.Clear();
			m_sSelected = "";
			m_sQuestion = "";
			Redraw();
			if (m_iType == NETSCAN)
				Request0("rcw_netscan");
			else
				Refresh();

			return true;
		}

		if (id == ID_YES)
		{
			m_sQuestion = "";
			if (m_aPending.Count() == 6)
			{
				m_aPending[5] = "1";
				Request("rcw_act", m_aPending);
			}

			Redraw();
			return true;
		}

		if (id == ID_NO)
		{
			m_sQuestion = "";
			Status("Operation cancelled.");
			Redraw();
			return true;
		}

		if (id == ID_BYID)
		{
			if (!m_sCode.IsEmpty())
				Request2("rcw_byid", m_iType.ToString(), m_sCode);

			return true;
		}

		if (id >= ID_ACT && id < ID_ACT + 20)
		{
			if (m_iType == NETSCAN)
			{
				Status("Scanning...");
				Request0("rcw_netscan");
				return true;
			}

			int i = id - ID_ACT;
			if (i < m_aActions.Count())
				Act(m_aActions[i]);

			return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected void Act(string action)
	{
		string target = m_sSelected;
		string value = m_sValue;
		string a = action;
		switch (action)
		{
			case "allon": target = "a"; a = "on"; break;
			case "alloff": target = "a"; a = "off"; break;
			case "lightson": a = "lights"; value = "on"; break;
			case "lightsoff": a = "lights"; value = "off"; break;
			case "engineon": a = "engine"; value = "on"; break;
			case "engineoff": a = "engine"; value = "off"; break;
		}

		if (m_iType == ROOT_RCW_EType.DRONE && a != "disable")
		{
			value = a;
			a = "side";
		}

		if (target.IsEmpty())
		{
			Status("Select a device first.");
			return;
		}

		if (m_iType == ROOT_RCW_EType.DATABASE)
		{
			Request1("rcw_download", target);
			return;
		}

		m_aPending.Clear();
		m_aPending.Insert(m_iType.ToString());
		m_aPending.Insert(target);
		m_aPending.Insert(a);
		m_aPending.Insert(value);
		m_aPending.Insert(m_sDoor);
		m_aPending.Insert("0");
		array<string> args = {};
		args.Copy(m_aPending);
		Request("rcw_act", args);
	}

	//------------------------------------------------------------------------------------------------
	override bool OnUiChange(Widget w, int id, bool finished)
	{
		if (id == ID_CODE && m_wCode)
			m_sCode = m_wCode.GetText();
		else if (id == ID_DOOR && m_wDoor)
			m_sDoor = m_wDoor.GetText();
		else if (id == ID_VALUE && m_wValue)
			m_sValue = m_wValue.GetText();
		else
			return false;

		if (finished && id == ID_CODE && !m_sCode.IsEmpty())
			Request2("rcw_byid", m_iType.ToString(), m_sCode);

		return true;
	}
}
