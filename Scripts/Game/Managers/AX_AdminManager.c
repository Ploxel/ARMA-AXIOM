// ============================================================
// AXIOM Framework — AX_AdminManager.c
// Persistent logging, admin permission levels, exploit flags.
// ============================================================

enum AX_AdminLevel
{
	NONE      = 0,
	MODERATOR = 1,
	ADMIN     = 2,
	SUPERADMIN = 3
}

class AX_LogEntry
{
	string timestamp;
	string category;
	string playerUID;
	string message;
	int severity;	// 0=info, 1=warn, 2=critical
}

class AX_AdminManager
{
	private static ref AX_AdminManager s_Instance;

	// playerUID -> admin level
	private ref map<string, AX_AdminLevel> m_mAdmins = new map<string, AX_AdminLevel>();

	// In-memory log buffer — flushed periodically to disk
	private ref array<ref AX_LogEntry> m_aLogBuffer = new array<ref AX_LogEntry>();

	private static const string LOG_PATH = "$profile:AXIOM/Logs/";
	private static const int LOG_FLUSH_INTERVAL_MS = 30000;	// 30 seconds

	private ref ScriptCallQueue m_FlushQueue;

	static AX_AdminManager GetInstance()
	{
		if (!s_Instance)
			s_Instance = new AX_AdminManager();
		return s_Instance;
	}

	void Initialize()
	{
		FileIO.MakeDirectory(LOG_PATH);
		StartFlushTimer();

		// Subscribe to log events from other systems
		// AX_EventBus handles this via listener pattern
		Print("[AXIOM:Admin] Initialized. Log dir: " + LOG_PATH);
	}

	// --------------------------------------------------------
	// Permission checks
	// --------------------------------------------------------
	bool IsAdmin(int playerId)
	{
		return GetAdminLevel(playerId) >= AX_AdminLevel.ADMIN;
	}

	bool IsModerator(int playerId)
	{
		return GetAdminLevel(playerId) >= AX_AdminLevel.MODERATOR;
	}

	AX_AdminLevel GetAdminLevel(int playerId)
	{
		PlayerController pc = GetGame().GetPlayerManager().GetPlayerController(playerId);
		if (!pc)
			return AX_AdminLevel.NONE;

		string uid = pc.GetPlayerId();
		if (!m_mAdmins.Contains(uid))
			return AX_AdminLevel.NONE;

		return m_mAdmins[uid];
	}

	void SetAdminLevel(string playerUID, AX_AdminLevel level)
	{
		if (m_mAdmins.Contains(playerUID))
			m_mAdmins.Set(playerUID, level);
		else
			m_mAdmins.Insert(playerUID, level);

		Log("ADMIN", playerUID, string.Format("Admin level set to %1", level), 0);
	}

	// --------------------------------------------------------
	// Logging
	// --------------------------------------------------------
	void Log(string category, string playerUID, string message, int severity = 0)
	{
		AX_LogEntry entry = new AX_LogEntry();
		entry.timestamp = System.GetTickCount().ToString();
		entry.category  = category;
		entry.playerUID = playerUID;
		entry.message   = message;
		entry.severity  = severity;

		m_aLogBuffer.Insert(entry);

		// Also print to server console for real-time monitoring
		string formatted = string.Format("[AXIOM:%1] [%2] %3", category, playerUID, message);
		switch (severity)
		{
			case 1: Print(formatted, LogLevel.WARNING); break;
			case 2: Print(formatted, LogLevel.ERROR);   break;
			default: Print(formatted);                  break;
		}
	}

	// --------------------------------------------------------
	// Flush buffer to disk
	// --------------------------------------------------------
	protected void StartFlushTimer()
	{
		m_FlushQueue = GetGame().GetCallqueue();
		if (m_FlushQueue)
			m_FlushQueue.CallLater(FlushLog, LOG_FLUSH_INTERVAL_MS, true);
	}

	protected void FlushLog()
	{
		if (m_aLogBuffer.IsEmpty())
			return;

		// Build log filename: AXIOM_2025-01-01.log
		string filename = LOG_PATH + "AXIOM_" + System.GetTickCount().ToString() + ".log";
		FileHandle file = FileIO.OpenFile(filename, FileMode.APPEND);

		if (!file)
		{
			Print("[AXIOM:Admin] ERROR — Could not open log file for writing.", LogLevel.ERROR);
			return;
		}

		foreach (AX_LogEntry entry : m_aLogBuffer)
		{
			string line = string.Format("[%1][%2][%3] %4",
				entry.timestamp, entry.category, entry.playerUID, entry.message);
			file.WriteLine(line);
		}

		FileIO.CloseFile(file);
		m_aLogBuffer.Clear();
	}
}

// ============================================================
// AXIOM Framework — AX_ExploitGuard.c
// Common exploit prevention. Runs on server only.
// ============================================================

class AX_PlayerGuardRecord
{
	int playerId;
	int rpcCallsThisSecond;
	int lastRPCTick;
	int teleportCount;
	vector lastPosition;
	bool isFlagged;
}

class AX_ExploitGuard
{
	private static ref AX_ExploitGuard s_Instance;

	private ref map<int, ref AX_PlayerGuardRecord> m_mRecords = new map<int, ref AX_PlayerGuardRecord>();

	// Thresholds
	private static const int MAX_RPC_PER_SECOND  = 20;
	private static const float MAX_TELEPORT_DIST  = 50.0;	// meters per tick
	private static const int TELEPORT_FLAG_COUNT  = 3;		// flags before kick

	static AX_ExploitGuard GetInstance()
	{
		if (!s_Instance)
			s_Instance = new AX_ExploitGuard();
		return s_Instance;
	}

	void Initialize()
	{
		Print("[AXIOM:ExploitGuard] Initialized.");
	}

	void RegisterPlayer(int playerId)
	{
		AX_PlayerGuardRecord record = new AX_PlayerGuardRecord();
		record.playerId = playerId;
		m_mRecords.Insert(playerId, record);
	}

	void UnregisterPlayer(int playerId)
	{
		m_mRecords.Remove(playerId);
	}

	// --------------------------------------------------------
	// RPC rate limiting — call from network handler on each RPC
	// --------------------------------------------------------
	bool CheckRPCRate(int playerId)
	{
		if (!m_mRecords.Contains(playerId))
			return true;

		AX_PlayerGuardRecord record = m_mRecords[playerId];
		int now = System.GetTickCount();

		if (now - record.lastRPCTick > 1000)
		{
			record.rpcCallsThisSecond = 0;
			record.lastRPCTick = now;
		}

		record.rpcCallsThisSecond++;

		if (record.rpcCallsThisSecond > MAX_RPC_PER_SECOND)
		{
			FlagPlayer(playerId, "RPC rate limit exceeded");
			return false;
		}

		return true;
	}

	// --------------------------------------------------------
	// Position validation — call on movement events
	// --------------------------------------------------------
	bool ValidatePosition(int playerId, vector newPos)
	{
		if (!m_mRecords.Contains(playerId))
			return true;

		AX_PlayerGuardRecord record = m_mRecords[playerId];

		float dist = vector.Distance(record.lastPosition, newPos);

		if (dist > MAX_TELEPORT_DIST && record.lastPosition != vector.Zero)
		{
			record.teleportCount++;
			FlagPlayer(playerId, string.Format("Suspicious movement: %1m", dist));

			if (record.teleportCount >= TELEPORT_FLAG_COUNT)
			{
				KickPlayer(playerId, "Repeated position exploit detected.");
				return false;
			}
		}
		else
		{
			// Reset on normal movement
			if (record.teleportCount > 0)
				record.teleportCount--;
		}

		record.lastPosition = newPos;
		return true;
	}

	// --------------------------------------------------------
	// Actions
	// --------------------------------------------------------
	protected void FlagPlayer(int playerId, string reason)
	{
		if (!m_mRecords.Contains(playerId))
			return;

		m_mRecords[playerId].isFlagged = true;

		AX_AdminManager.GetInstance().Log("EXPLOIT", playerId.ToString(),
			string.Format("FLAGGED — %1", reason), 2);

		AX_EventBus.GetInstance().Dispatch(AX_Events.EXPLOIT_DETECTED);
	}

	protected void KickPlayer(int playerId, string reason)
	{
		AX_AdminManager.GetInstance().Log("EXPLOIT", playerId.ToString(),
			string.Format("KICKED — %1", reason), 2);

		// Reforger kick API
		GetGame().GetPlayerManager().KickPlayer(playerId, PlayerManagerKickReason.KICK, reason);
	}

	bool IsPlayerFlagged(int playerId)
	{
		if (!m_mRecords.Contains(playerId))
			return false;
		return m_mRecords[playerId].isFlagged;
	}
}
