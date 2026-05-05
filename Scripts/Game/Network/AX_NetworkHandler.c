// ============================================================
// AXIOM Framework — AX_NetworkHandler.c
// Secure RPC abstraction layer.
// Clients send INTENTIONS. Server validates and applies.
// Never trust the client.
// ============================================================

class AX_NetworkHandler
{
	private static ref AX_NetworkHandler s_Instance;

	static AX_NetworkHandler GetInstance()
	{
		if (!s_Instance)
			s_Instance = new AX_NetworkHandler();
		return s_Instance;
	}

	// --------------------------------------------------------
	// Server -> Client messaging
	// Wraps payload as a typed RPC message string.
	// Client-side AX_HUD component receives and routes these.
	// --------------------------------------------------------
	static void SendToClient(int playerId, string messageType, string jsonPayload)
	{
		if (!Replication.IsServer())
			return;

		// In Reforger, use ScriptRPC or a networked component.
		// This stub represents the call — wire to your RPC component.
		//
		// Example integration:
		//   PlayerController pc = GetGame().GetPlayerManager().GetPlayerController(playerId);
		//   AX_PlayerComponent comp = AX_PlayerComponent.Cast(pc.FindComponent(AX_PlayerComponent));
		//   if (comp) comp.RPC_ReceiveMessage(messageType, jsonPayload);

		Print(string.Format("[AXIOM:Net] -> Player %1 | %2 | %3", playerId, messageType, jsonPayload));
	}

	// --------------------------------------------------------
	// Client -> Server RPC entry point
	// All client RPCs go through here for rate limiting.
	// --------------------------------------------------------
	static bool ReceiveFromClient(int playerId, string messageType, string jsonPayload)
	{
		if (!Replication.IsServer())
			return false;

		// Exploit guard: rate limit all incoming RPCs
		if (!AX_ExploitGuard.GetInstance().CheckRPCRate(playerId))
		{
			Print(string.Format("[AXIOM:Net] RPC rate limit — dropped: player %1, type %2", playerId, messageType),
				LogLevel.WARNING);
			return false;
		}

		// Route to handler
		switch (messageType)
		{
			case "CharacterCreate":    HandleCharacterCreate(playerId, jsonPayload);    break;
			case "SendChatIC":         HandleSendChatIC(playerId, jsonPayload);         break;
			case "SendChatCommand":    HandleSendChatCommand(playerId, jsonPayload);    break;
			case "PayPlayer":          HandlePayPlayer(playerId, jsonPayload);          break;
			case "DoorInteract":       HandleDoorInteract(playerId, jsonPayload);       break;
			case "ConsumeItem":        HandleConsumeItem(playerId, jsonPayload);        break;

			default:
				Print(string.Format("[AXIOM:Net] Unknown RPC type: %1 from player %2",
					messageType, playerId), LogLevel.WARNING);
				return false;
		}

		return true;
	}

	// --------------------------------------------------------
	// RPC Handlers — server-side validation and dispatch
	// --------------------------------------------------------

	protected static void HandleCharacterCreate(int playerId, string json)
	{
		// Validate player doesn't already have a character
		if (AX_PersistenceManager.GetInstance().IsCharacterCreated(playerId))
		{
			Print(string.Format("[AXIOM:Net] Duplicate character creation attempt: player %1", playerId),
				LogLevel.WARNING);
			return;
		}

		// Parse fields from JSON
		string firstName  = AX_JsonUtil.ExtractString(json, "firstName");
		string lastName   = AX_JsonUtil.ExtractString(json, "lastName");
		string classId    = AX_JsonUtil.ExtractString(json, "classId");

		bool success = AX_CharacterManager.GetInstance().FinalizeCharacterCreation(
			playerId, firstName, lastName, classId);

		if (success)
		{
			SendToClient(playerId, "CharacterCreateSuccess", "{}");
		}
		else
		{
			SendToClient(playerId, "CharacterCreateFailed",
				"{\"reason\":\"Invalid data. Check name length and class ID.\"}");
		}
	}

	protected static void HandleSendChatIC(int playerId, string json)
	{
		// Block if character not created
		if (!AX_PersistenceManager.GetInstance().IsCharacterCreated(playerId))
			return;

		string message = AX_JsonUtil.ExtractString(json, "message");
		AX_SocialManager.GetInstance().SendICMessage(playerId, message);
	}

	protected static void HandleSendChatCommand(int playerId, string json)
	{
		string input = AX_JsonUtil.ExtractString(json, "input");
		AX_SocialManager.GetInstance().ProcessChatCommand(playerId, input);
	}

	protected static void HandlePayPlayer(int playerId, string json)
	{
		int targetId = AX_JsonUtil.ExtractInt(json, "targetId");
		int amount   = AX_JsonUtil.ExtractInt(json, "amount");

		if (amount <= 0 || amount > 10000)
		{
			SendToClient(playerId, "TransactionFailed", "{\"reason\":\"Invalid amount.\"}");
			return;
		}

		AX_TransactionResult result = AX_EconomyManager.GetInstance().Transfer(
			playerId, targetId, amount, "Player payment");

		if (result == AX_TransactionResult.SUCCESS)
		{
			SendToClient(playerId, "TransactionSuccess",
				string.Format("{\"amount\":%1}", amount));
		}
		else
		{
			SendToClient(playerId, "TransactionFailed",
				"{\"reason\":\"Transaction failed. Check your balance.\"}");
		}
	}

	protected static void HandleDoorInteract(int playerId, string json)
	{
		string doorId = AX_JsonUtil.ExtractString(json, "doorId");
		bool lock     = AX_JsonUtil.ExtractInt(json, "lock") == 1;

		PlayerController pc = GetGame().GetPlayerManager().GetPlayerController(playerId);
		if (!pc)
			return;

		string uid = pc.GetPlayerId();
		bool success = AX_WorldManager.GetInstance().SetDoorLocked(doorId, uid, lock);

		if (!success)
		{
			SendToClient(playerId, "DoorActionFailed", "{\"reason\":\"You don't have access to this door.\"}");
		}

		AX_AdminManager.GetInstance().Log("DOOR", uid,
			string.Format("Door %1 %2", doorId, lock ? "locked" : "unlocked"));
	}

	protected static void HandleConsumeItem(int playerId, string json)
	{
		string itemId = AX_JsonUtil.ExtractString(json, "itemId");

		// TODO: Validate item in player inventory
		// Then call AX_SurvivalManager to apply effects

		AX_AdminManager.GetInstance().Log("ITEM", playerId.ToString(),
			string.Format("Consumed item: %1", itemId));
	}
}
