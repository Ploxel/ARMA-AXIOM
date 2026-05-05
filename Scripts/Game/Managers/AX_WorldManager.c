// ============================================================
// AXIOM Framework — AX_WorldManager.c
// Networked date & time, door ownership, zone management.
// ============================================================

class AX_DateTime
{
	int year   = 2025;
	int month  = 1;
	int day    = 1;
	int hour   = 8;
	int minute = 0;

	string Format()
	{
		return string.Format("%1/%2/%3 %4:%5",
			day.ToString().PadLeft(2, "0"),
			month.ToString().PadLeft(2, "0"),
			year,
			hour.ToString().PadLeft(2, "0"),
			minute.ToString().PadLeft(2, "0"));
	}
}

class AX_DoorRecord
{
	string doorEntityId;
	string ownerUID;		// Empty = unowned
	bool isLocked;
	ref array<string> accessList;	// UIDs with access

	void AX_DoorRecord()
	{
		accessList = new array<string>();
		isLocked = false;
	}
}

class AX_WorldManager
{
	private static ref AX_WorldManager s_Instance;

	private ref AX_DateTime m_DateTime = new AX_DateTime();

	// Configurable time scale (1.0 = real time, 2.0 = 2x speed, etc.)
	private float m_fTimeScale = 4.0;

	// Minutes of real time per game-minute
	private float m_fGameMinuteInterval = 15.0;	// 15 real seconds = 1 game minute

	private ref map<string, ref AX_DoorRecord> m_mDoors = new map<string, ref AX_DoorRecord>();

	private ref ScriptCallQueue m_TickQueue;

	static AX_WorldManager GetInstance()
	{
		if (!s_Instance)
			s_Instance = new AX_WorldManager();
		return s_Instance;
	}

	void Initialize()
	{
		// TODO: load starting date/time from config
		StartTimeTick();
		Print(string.Format("[AXIOM:World] Initialized. Time scale: %1x", m_fTimeScale));
	}

	// --------------------------------------------------------
	// Date & Time
	// --------------------------------------------------------
	protected void StartTimeTick()
	{
		m_TickQueue = GetGame().GetCallqueue();
		if (m_TickQueue)
			m_TickQueue.CallLater(AdvanceMinute, m_fGameMinuteInterval * 1000, true);
	}

	protected void AdvanceMinute()
	{
		m_DateTime.minute++;

		if (m_DateTime.minute >= 60)
		{
			m_DateTime.minute = 0;
			m_DateTime.hour++;
		}

		if (m_DateTime.hour >= 24)
		{
			m_DateTime.hour = 0;
			m_DateTime.day++;
			// TODO: handle month/year rollover properly
		}

		// Broadcast to all clients
		BroadcastDateTime();
		AX_EventBus.GetInstance().Dispatch(AX_Events.DATE_TIME_UPDATED);
	}

	protected void BroadcastDateTime()
	{
		string payload = string.Format("{\"year\":%1,\"month\":%2,\"day\":%3,\"hour\":%4,\"minute\":%5}",
			m_DateTime.year, m_DateTime.month, m_DateTime.day,
			m_DateTime.hour, m_DateTime.minute);

		PlayerManager pm = GetGame().GetPlayerManager();
		array<int> players = new array<int>();
		pm.GetPlayers(players);

		foreach (int playerId : players)
			AX_NetworkHandler.SendToClient(playerId, "DateTimeSync", payload);
	}

	AX_DateTime GetDateTime()     { return m_DateTime; }
	string GetFormattedDateTime() { return m_DateTime.Format(); }

	// --------------------------------------------------------
	// Door system
	// --------------------------------------------------------
	void RegisterDoor(string doorEntityId)
	{
		if (m_mDoors.Contains(doorEntityId))
			return;

		AX_DoorRecord record = new AX_DoorRecord();
		record.doorEntityId = doorEntityId;
		m_mDoors.Insert(doorEntityId, record);
	}

	bool SetDoorOwner(string doorEntityId, string ownerUID)
	{
		if (!m_mDoors.Contains(doorEntityId))
			return false;

		m_mDoors[doorEntityId].ownerUID = ownerUID;
		return true;
	}

	bool SetDoorLocked(string doorEntityId, string requestingUID, bool locked)
	{
		if (!m_mDoors.Contains(doorEntityId))
			return false;

		AX_DoorRecord record = m_mDoors[doorEntityId];

		// Only owner can lock/unlock
		if (record.ownerUID != requestingUID && !record.accessList.Contains(requestingUID))
			return false;

		record.isLocked = locked;
		AX_EventBus.GetInstance().Dispatch(AX_Events.DOOR_INTERACTED);
		return true;
	}

	bool CanAccessDoor(string doorEntityId, string playerUID)
	{
		if (!m_mDoors.Contains(doorEntityId))
			return true;	// Unregistered doors are always open

		AX_DoorRecord record = m_mDoors[doorEntityId];

		if (!record.isLocked)
			return true;
		if (record.ownerUID == playerUID)
			return true;
		if (record.accessList.Contains(playerUID))
			return true;

		return false;
	}

	void GrantDoorAccess(string doorEntityId, string ownerUID, string grantToUID)
	{
		if (!m_mDoors.Contains(doorEntityId))
			return;

		AX_DoorRecord record = m_mDoors[doorEntityId];
		if (record.ownerUID != ownerUID)
			return;

		if (!record.accessList.Contains(grantToUID))
			record.accessList.Insert(grantToUID);
	}

	void RevokeDoorAccess(string doorEntityId, string ownerUID, string revokeUID)
	{
		if (!m_mDoors.Contains(doorEntityId))
			return;

		AX_DoorRecord record = m_mDoors[doorEntityId];
		if (record.ownerUID != ownerUID)
			return;

		int idx = record.accessList.Find(revokeUID);
		if (idx != -1)
			record.accessList.Remove(idx);
	}
}
