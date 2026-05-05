// ============================================================
// AXIOM Framework — AX_SocialManager.c
// In-character chatbox, chat command registry, and
// fire-and-forget notification system.
// ============================================================

// --------------------------------------------------------
// Chat command registration
// --------------------------------------------------------
class AX_ChatCommand
{
	string command;			// e.g. "/me", "/job", "/pay"
	string description;
	bool adminOnly;

	void AX_ChatCommand(string cmd, string desc, bool adminOnly = false)
	{
		command     = cmd;
		description = desc;
		this.adminOnly = adminOnly;
	}

	// Override — receives (playerId, args array)
	void Execute(int playerId, array<string> args) {}
}

// --------------------------------------------------------
// Notification types
// --------------------------------------------------------
enum AX_NotificationType
{
	INFO,
	SUCCESS,
	WARNING,
	ERROR,
	ROLEPLAY		// IC flavour notifications
}

class AX_SocialManager
{
	private static ref AX_SocialManager s_Instance;

	// Registered chat commands
	private ref map<string, ref AX_ChatCommand> m_mCommands = new map<string, ref AX_ChatCommand>();

	// IC chat range (meters) — messages outside this range are not received
	private float m_fICChatRange = 20.0;

	// OOC is global by default
	private bool m_bOOCEnabled = true;

	static AX_SocialManager GetInstance()
	{
		if (!s_Instance)
			s_Instance = new AX_SocialManager();
		return s_Instance;
	}

	void Initialize()
	{
		RegisterDefaultCommands();
		Print(string.Format("[AXIOM:Social] Initialized. %1 commands registered.", m_mCommands.Count()));
	}

	// --------------------------------------------------------
	// IC Chat
	// --------------------------------------------------------

	// Called server-side when a player sends an IC message
	void SendICMessage(int senderId, string message)
	{
		// Sanitize
		message = SanitizeMessage(message);
		if (message.IsEmpty())
			return;

		string senderName = AX_CharacterManager.GetInstance().GetFullName(senderId);
		IEntity senderEntity = GetGame().GetPlayerManager().GetPlayerControlledEntity(senderId);

		if (!senderEntity)
			return;

		vector senderPos = senderEntity.GetOrigin();

		// Find all players within range and send the message
		PlayerManager pm = GetGame().GetPlayerManager();
		array<int> players = new array<int>();
		pm.GetPlayers(players);

		string payload = string.Format("{\"sender\":\"%1\",\"message\":\"%2\",\"type\":\"ic\"}",
			senderName, message);

		foreach (int playerId : players)
		{
			IEntity entity = pm.GetPlayerControlledEntity(playerId);
			if (!entity)
				continue;

			float dist = vector.Distance(senderPos, entity.GetOrigin());
			if (dist <= m_fICChatRange)
				AX_NetworkHandler.SendToClient(playerId, "ChatMessage", payload);
		}

		// Log to admin
		Print(string.Format("[AXIOM:Chat][IC] %1: %2", senderName, message));
		AX_EventBus.GetInstance().Dispatch(AX_Events.CHAT_MESSAGE_IC);
	}

	// /me action (third-person emote)
	void SendMeAction(int senderId, string action)
	{
		action = SanitizeMessage(action);
		if (action.IsEmpty())
			return;

		string senderName = AX_CharacterManager.GetInstance().GetFullName(senderId);
		string full = string.Format("* %1 %2", senderName, action);

		// Same range logic as IC chat
		SendRangedRaw(senderId, full, "me");
	}

	// --------------------------------------------------------
	// Chat Commands
	// --------------------------------------------------------
	void RegisterCommand(AX_ChatCommand cmd)
	{
		if (!cmd || cmd.command.IsEmpty())
			return;

		m_mCommands.Insert(cmd.command, cmd);
		Print(string.Format("[AXIOM:Social] Command registered: %1", cmd.command));
	}

	// Called by network handler when a player sends a message starting with /
	bool ProcessChatCommand(int playerId, string rawInput)
	{
		if (!rawInput.StartsWith("/"))
			return false;

		array<string> parts = new array<string>();
		rawInput.Split(" ", parts, true);

		if (parts.IsEmpty())
			return false;

		string cmd = parts[0].ToLower();

		if (!m_mCommands.Contains(cmd))
		{
			SendNotification(playerId, string.Format("Unknown command: %1", cmd), AX_NotificationType.ERROR);
			return true;
		}

		AX_ChatCommand handler = m_mCommands[cmd];

		// Admin check
		if (handler.adminOnly && !AX_AdminManager.GetInstance().IsAdmin(playerId))
		{
			SendNotification(playerId, "You do not have permission to use this command.", AX_NotificationType.ERROR);
			return true;
		}

		// Build args array (everything after the command)
		array<string> args = new array<string>();
		for (int i = 1; i < parts.Count(); i++)
			args.Insert(parts[i]);

		handler.Execute(playerId, args);
		AX_EventBus.GetInstance().Dispatch(AX_Events.CHAT_COMMAND);

		return true;
	}

	// --------------------------------------------------------
	// Notifications (fire-and-forget)
	// --------------------------------------------------------
	void SendNotification(int playerId, string message, AX_NotificationType type = AX_NotificationType.INFO, float duration = 5.0)
	{
		string typeStr;
		switch (type)
		{
			case AX_NotificationType.SUCCESS:  typeStr = "success";  break;
			case AX_NotificationType.WARNING:  typeStr = "warning";  break;
			case AX_NotificationType.ERROR:    typeStr = "error";    break;
			case AX_NotificationType.ROLEPLAY: typeStr = "roleplay"; break;
			default:                           typeStr = "info";     break;
		}

		string payload = string.Format("{\"message\":\"%1\",\"type\":\"%2\",\"duration\":%3}",
			message, typeStr, duration);

		AX_NetworkHandler.SendToClient(playerId, "Notification", payload);
		AX_EventBus.GetInstance().Dispatch(AX_Events.NOTIFICATION_SENT);
	}

	// Broadcast notification to all players
	void BroadcastNotification(string message, AX_NotificationType type = AX_NotificationType.INFO, float duration = 7.0)
	{
		PlayerManager pm = GetGame().GetPlayerManager();
		array<int> players = new array<int>();
		pm.GetPlayers(players);

		foreach (int playerId : players)
			SendNotification(playerId, message, type, duration);
	}

	// --------------------------------------------------------
	// Default commands
	// --------------------------------------------------------
	protected void RegisterDefaultCommands()
	{
		// /help
		RegisterCommand(new AX_HelpCommand());

		// /me
		RegisterCommand(new AX_MeCommand());

		// /pay <player> <amount>
		RegisterCommand(new AX_PayCommand());

		// /job
		RegisterCommand(new AX_JobCommand());

		// /time
		RegisterCommand(new AX_TimeCommand());
	}

	// --------------------------------------------------------
	// Utils
	// --------------------------------------------------------
	protected string SanitizeMessage(string msg)
	{
		// Strip leading/trailing whitespace
		msg.TrimInPlace();

		// Cap length
		if (msg.Length() > 256)
			msg = msg.Substring(0, 256);

		return msg;
	}

	protected void SendRangedRaw(int senderId, string formattedMessage, string type)
	{
		IEntity senderEntity = GetGame().GetPlayerManager().GetPlayerControlledEntity(senderId);
		if (!senderEntity)
			return;

		vector senderPos = senderEntity.GetOrigin();
		PlayerManager pm = GetGame().GetPlayerManager();
		array<int> players = new array<int>();
		pm.GetPlayers(players);

		string payload = string.Format("{\"message\":\"%1\",\"type\":\"%2\"}", formattedMessage, type);

		foreach (int playerId : players)
		{
			IEntity entity = pm.GetPlayerControlledEntity(playerId);
			if (!entity)
				continue;

			if (vector.Distance(senderPos, entity.GetOrigin()) <= m_fICChatRange)
				AX_NetworkHandler.SendToClient(playerId, "ChatMessage", payload);
		}
	}
}

// --------------------------------------------------------
// Built-in command implementations
// --------------------------------------------------------

class AX_HelpCommand : AX_ChatCommand
{
	void AX_HelpCommand() { super("/help", "List available commands."); }

	override void Execute(int playerId, array<string> args)
	{
		AX_SocialManager.GetInstance().SendNotification(playerId,
			"Available: /help /me /pay /job /time", AX_NotificationType.INFO, 8.0);
	}
}

class AX_MeCommand : AX_ChatCommand
{
	void AX_MeCommand() { super("/me", "Perform a roleplay action."); }

	override void Execute(int playerId, array<string> args)
	{
		string action = string.Join(" ", args);
		AX_SocialManager.GetInstance().SendMeAction(playerId, action);
	}
}

class AX_PayCommand : AX_ChatCommand
{
	void AX_PayCommand() { super("/pay", "Pay another player. Usage: /pay <name> <amount>"); }

	override void Execute(int playerId, array<string> args)
	{
		// TODO: resolve player name to ID, then call AX_EconomyManager.Transfer()
		AX_SocialManager.GetInstance().SendNotification(playerId,
			"Usage: /pay <playername> <amount>", AX_NotificationType.INFO);
	}
}

class AX_JobCommand : AX_ChatCommand
{
	void AX_JobCommand() { super("/job", "Show your current character class."); }

	override void Execute(int playerId, array<string> args)
	{
		AX_CharacterSaveData data = AX_PersistenceManager.GetInstance().GetDataByPlayerId(playerId);
		if (!data)
			return;

		string msg = string.Format("Your class: %1", data.characterClass);
		AX_SocialManager.GetInstance().SendNotification(playerId, msg, AX_NotificationType.INFO);
	}
}

class AX_TimeCommand : AX_ChatCommand
{
	void AX_TimeCommand() { super("/time", "Show the current in-game time and date."); }

	override void Execute(int playerId, array<string> args)
	{
		string timeStr = AX_WorldManager.GetInstance().GetFormattedDateTime();
		AX_SocialManager.GetInstance().SendNotification(playerId, timeStr, AX_NotificationType.ROLEPLAY);
	}
}
