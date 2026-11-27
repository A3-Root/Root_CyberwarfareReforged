//! Entity reference that works on every machine: "<x> <y> <z>|<prefab>", found again by a 1 m position query
//! (terrain buildings and lamps have no replication id).
class ROOT_RCW_Ref
{
	protected static IEntity s_Found;
	protected static vector s_vPos;
	protected static string s_sPrefab;
	protected static float s_fBest;

	//------------------------------------------------------------------------------------------------
	static string Of(IEntity e)
	{
		if (!e)
			return "";

		vector p = e.GetOrigin();
		return string.Format("%1 %2 %3|%4", p[0], p[1], p[2], Prefab(e));
	}

	//------------------------------------------------------------------------------------------------
	static string Prefab(IEntity e)
	{
		if (!e || !e.GetPrefabData())
			return "";

		return e.GetPrefabData().GetPrefabName();
	}

	//------------------------------------------------------------------------------------------------
	static IEntity Resolve(string eref)
	{
		int sep = eref.IndexOf("|");
		string pos = eref;
		s_sPrefab = "";
		if (sep >= 0)
		{
			pos = eref.Substring(0, sep);
			s_sPrefab = eref.Substring(sep + 1, eref.Length() - sep - 1);
		}

		array<string> c = {};
		pos.Split(" ", c, true);
		if (c.Count() < 3 || !GetGame().GetWorld())
			return null;

		s_vPos = Vector(c[0].ToFloat(), c[1].ToFloat(), c[2].ToFloat());
		s_Found = null;
		s_fBest = 1;
		GetGame().GetWorld().QueryEntitiesBySphere(s_vPos, 1, Match, null, EQueryEntitiesFlags.ALL);
		return s_Found;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Match(IEntity e)
	{
		if (!s_sPrefab.IsEmpty() && Prefab(e) != s_sPrefab)
			return true;

		float d = vector.Distance(e.GetOrigin(), s_vPos);
		if (d < s_fBest)
		{
			s_fBest = d;
			s_Found = e;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Parses "x y z" (or "x z").
	static vector Pos(string text)
	{
		array<string> c = {};
		text.Split(" ", c, true);
		if (c.Count() >= 3)
			return Vector(c[0].ToFloat(), c[1].ToFloat(), c[2].ToFloat());

		if (c.Count() == 2)
			return Vector(c[0].ToFloat(), 0, c[1].ToFloat());

		return vector.Zero;
	}

	//------------------------------------------------------------------------------------------------
	static string PosStr(vector p)
	{
		return string.Format("%1 %2 %3", p[0], p[1], p[2]);
	}
}
