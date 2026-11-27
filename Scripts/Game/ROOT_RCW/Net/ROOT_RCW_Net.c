//! Cyber Warfare message ids. Server -> client and client -> server, data = ROOT_AER_Codec fields.
enum ROOT_RCW_EOp
{
	CHUNK,			//!< Leading part of a long message
	SETTINGS,		//!< Server: ROOT_RCW_Settings.PackClient
	LIGHT,			//!< Server: entity ref, on (1/0)
	DOOR_LOCK,		//!< Server: entity ref, door index, locked (1/0)
	GPS_MARKER,		//!< Server: marker id, x, z, text, colour, active (1/0)
	GPS_REMOVE,		//!< Server: marker id
	GM_FIELDS,		//!< Server: key, title, packed fields
	GM_QUERY,		//!< Client: key, targets, cursor position
	GM_EXEC,		//!< Client: key, targets, cursor position, values
	GPS_ITEM,		//!< Client: tracker item ref, action (attach / sweep)
	SOUND			//!< Server: alarm tone near the player
}

//! Transport of Cyber Warfare messages over SCR_PlayerController. SP and listen host: handled directly.
class ROOT_RCW_Net
{
	protected static ref map<int, string> s_mBuffer = new map<int, string>();
	protected static string s_sClientBuffer;

	//------------------------------------------------------------------------------------------------
	//! Server: message to one player.
	static void SendToPlayer(int playerId, ROOT_RCW_EOp op, string data)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
		if (!pc)
			return;

		int size = ROOT_AER_Net.CHUNK_SIZE;
		while (data.Length() > size)
		{
			pc.ROOT_RCW_Do(ROOT_RCW_EOp.CHUNK, data.Substring(0, size));
			data = data.Substring(size, data.Length() - size);
		}

		pc.ROOT_RCW_Do(op, data);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: message to every connected player.
	static void SendToAll(ROOT_RCW_EOp op, string data)
	{
		array<int> players = {};
		GetGame().GetPlayerManager().GetPlayers(players);
		foreach (int p : players)
		{
			SendToPlayer(p, op, data);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Client: message to the server.
	static void SendToServer(ROOT_RCW_EOp op, string data)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc)
			return;

		int size = ROOT_AER_Net.CHUNK_SIZE;
		while (data.Length() > size)
		{
			pc.ROOT_RCW_Ask(ROOT_RCW_EOp.CHUNK, data.Substring(0, size));
			data = data.Substring(size, data.Length() - size);
		}

		pc.ROOT_RCW_Ask(op, data);
	}

	//------------------------------------------------------------------------------------------------
	//! Client: message with replication ids of entities (Game Master targets).
	static void SendToServerIds(ROOT_RCW_EOp op, notnull array<RplId> ids, string data)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc)
			return;

		int size = ROOT_AER_Net.CHUNK_SIZE;
		while (data.Length() > size)
		{
			pc.ROOT_RCW_Ask(ROOT_RCW_EOp.CHUNK, data.Substring(0, size));
			data = data.Substring(size, data.Length() - size);
		}

		pc.ROOT_RCW_AskIds(op, ids, data);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: AER notification to a player.
	static void Notify(int playerId, string text)
	{
		array<string> f = {"Cyber Warfare", text};
		ROOT_AER_Net.SendToPlayer(playerId, ROOT_AER_EMsg.NOTIFY, ROOT_AER_Codec.Join(f));
	}

	//------------------------------------------------------------------------------------------------
	//! Server: message received from a client.
	static void OnServerReceive(int playerId, int op, string data, array<RplId> ids = null)
	{
		if (op == ROOT_RCW_EOp.CHUNK)
		{
			string have = s_mBuffer.Get(playerId);
			if (have.Length() + data.Length() > 131072)
			{
				s_mBuffer.Remove(playerId);
				return;
			}

			s_mBuffer.Set(playerId, have + data);
			return;
		}

		data = s_mBuffer.Get(playerId) + data;
		s_mBuffer.Remove(playerId);
		array<string> f = ROOT_AER_Codec.Split(data);
		switch (op)
		{
			case ROOT_RCW_EOp.GM_QUERY:
			case ROOT_RCW_EOp.GM_EXEC:
				ROOT_RCW_GmActions.OnRequest(playerId, op, f, ids);
				return;

			case ROOT_RCW_EOp.GPS_ITEM:
				ROOT_RCW_Gps.OnItemAction(playerId, f);
				return;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Client: message received from the server.
	static void OnClientReceive(int op, string data)
	{
		if (op == ROOT_RCW_EOp.CHUNK)
		{
			s_sClientBuffer += data;
			return;
		}

		data = s_sClientBuffer + data;
		s_sClientBuffer = "";
		array<string> f = ROOT_AER_Codec.Split(data);
		switch (op)
		{
			case ROOT_RCW_EOp.SETTINGS: ROOT_RCW_SettingsManager.Get().UnpackClient(data); return;
			case ROOT_RCW_EOp.LIGHT: ROOT_RCW_Lights.ApplyClient(f); return;
			case ROOT_RCW_EOp.DOOR_LOCK: ROOT_RCW_Doors.ApplyClient(f); return;
			case ROOT_RCW_EOp.GPS_MARKER: ROOT_RCW_Markers.Set(f); return;
			case ROOT_RCW_EOp.GPS_REMOVE: ROOT_RCW_Markers.Remove(f); return;
			case ROOT_RCW_EOp.GM_FIELDS: ROOT_RCW_GmClient.OnFields(f); return;
			case ROOT_RCW_EOp.SOUND: ROOT_AER_Sound.PlayLocal(ROOT_AER_Sound.ERROR); return;
		}
	}

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		s_mBuffer.Clear();
		s_sClientBuffer = "";
	}
}

//! Cyber Warfare RPCs. RpcAsk_ROOT_RCW: owning client -> server. RpcDo_ROOT_RCW: server -> owning client.
modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	void ROOT_RCW_Ask(int op, string data)
	{
		if (Replication.IsServer())
		{
			ROOT_RCW_Net.OnServerReceive(GetPlayerId(), op, data);
			return;
		}

		Rpc(RpcAsk_ROOT_RCW, op, data);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_ROOT_RCW(int op, string data)
	{
		ROOT_RCW_Net.OnServerReceive(GetPlayerId(), op, data);
	}

	//------------------------------------------------------------------------------------------------
	void ROOT_RCW_AskIds(int op, array<RplId> ids, string data)
	{
		if (Replication.IsServer())
		{
			ROOT_RCW_Net.OnServerReceive(GetPlayerId(), op, data, ids);
			return;
		}

		Rpc(RpcAsk_ROOT_RCW_Ids, op, ids, data);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_ROOT_RCW_Ids(int op, array<RplId> ids, string data)
	{
		if (ids && ids.Count() > 64)
			return;

		ROOT_RCW_Net.OnServerReceive(GetPlayerId(), op, data, ids);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: vehicle physics effect for the owner of the vehicle.
	void ROOT_RCW_VehicleFx(RplId id, int kind, float value)
	{
		if (GetGame().GetPlayerController() == this)
		{
			ROOT_RCW_Vehicles.OnFx(id, kind, value);
			return;
		}

		Rpc(RpcDo_ROOT_RCW_VehicleFx, id, kind, value);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ROOT_RCW_VehicleFx(RplId id, int kind, float value)
	{
		ROOT_RCW_Vehicles.OnFx(id, kind, value);
	}

	//------------------------------------------------------------------------------------------------
	void ROOT_RCW_Do(int op, string data)
	{
		if (GetGame().GetPlayerController() == this)
		{
			ROOT_RCW_Net.OnClientReceive(op, data);
			return;
		}

		Rpc(RpcDo_ROOT_RCW, op, data);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ROOT_RCW(int op, string data)
	{
		ROOT_RCW_Net.OnClientReceive(op, data);
	}
}

//! Sends settings and world state (lights, door locks) to joining players; cleans up leaving players.
modded class SCR_BaseGameMode
{
	//------------------------------------------------------------------------------------------------
	override void OnPlayerConnected(int playerId)
	{
		super.OnPlayerConnected(playerId);
		if (Replication.IsServer())
			GetGame().GetCallqueue().CallLater(ROOT_RCW_SendState, 3500, false, playerId);
	}

	//------------------------------------------------------------------------------------------------
	protected void ROOT_RCW_SendState(int playerId)
	{
		ROOT_RCW_Net.SendToPlayer(playerId, ROOT_RCW_EOp.SETTINGS, ROOT_RCW_SettingsManager.Get().PackClient());
		ROOT_RCW_Lights.SendState(playerId);
		ROOT_RCW_Doors.SendState(playerId);
	}
}
