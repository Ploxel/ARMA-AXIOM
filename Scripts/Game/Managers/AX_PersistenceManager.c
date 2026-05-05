// ============================================================
// AXIOM Framework — AX_PersistenceManager.c
// Server-side JSON persistence for character data.
// Each player gets a file: $profile:AXIOM/Data/<playerUID>.json
// ============================================================

class AX_CharacterSaveData
{
	// Identity
	string playerUID;
	string firstName;
	string lastName;
	string characterClass;
	string factionId;

	// Attributes (0–100)
	int strength;
	int endurance;
	int charisma;
	int intelligence;

	// Survival
	float hunger;		// 0.0–100.0
	float thirst;		// 0.0–100.0

	// Economy
	int currency;

	// Inventory — serialized item IDs and quantities
	ref array<string> inventoryItems;

	// Meta
	string lastSeen;	// ISO timestamp
	int playtimeSeconds;

	void AX_CharacterSaveData()
	{
		inventoryItems = new array<string>();
		hunger = 100.0;
		thirst = 100.0;
		currency = 0;
		strength = 10;
		endurance = 10;
		charisma = 10;
		intelligence = 10;
	}
}

class AX_PersistenceManager
{
	private static ref AX_PersistenceManager s_Instance;

	// In-memory cache: playerUID -> save data
	private ref map<string, ref AX_CharacterSaveData> m_mCache = new map<string, ref AX_CharacterSaveData>();

	// Save folder path
	private static const string SAVE_DIR = "$profile:AXIOM/Data/";

	static AX_PersistenceManager GetInstance()
	{
		if (!s_Instance)
			s_Instance = new AX_PersistenceManager();
		return s_Instance;
	}

	void Initialize()
	{
		// Ensure save directory exists
		FileIO.MakeDirectory(SAVE_DIR);
		Print("[AXIOM:Persistence] Initialized. Save dir: " + SAVE_DIR);
	}

	// --------------------------------------------------------
	// Called when a player connects — load their data
	// --------------------------------------------------------
	void OnPlayerConnected(int playerId)
	{
		string uid = GetPlayerUID(playerId);
		if (uid.IsEmpty())
			return;

		if (m_mCache.Contains(uid))
			return;	// Already cached

		AX_CharacterSaveData data = Load(uid);

		if (!data)
		{
			// First time player — create fresh record
			data = new AX_CharacterSaveData();
			data.playerUID = uid;
			Print(string.Format("[AXIOM:Persistence] New player: %1", uid));
		}
		else
		{
			Print(string.Format("[AXIOM:Persistence] Loaded save for: %1", uid));
		}

		m_mCache.Insert(uid, data);

		// Fire event so other systems can react
		AX_EventBus.GetInstance().Dispatch(AX_Events.CHARACTER_LOADED);
	}

	// --------------------------------------------------------
	// Called when a player disconnects — save and flush cache
	// --------------------------------------------------------
	void OnPlayerDisconnected(int playerId)
	{
		string uid = GetPlayerUID(playerId);
		if (uid.IsEmpty() || !m_mCache.Contains(uid))
			return;

		UpdateLastSeen(uid);
		Save(uid);
		m_mCache.Remove(uid);

		Print(string.Format("[AXIOM:Persistence] Saved and flushed: %1", uid));
	}

	// --------------------------------------------------------
	// Get in-memory data for a player (server only)
	// --------------------------------------------------------
	AX_CharacterSaveData GetData(string playerUID)
	{
		if (!m_mCache.Contains(playerUID))
			return null;

		return m_mCache[playerUID];
	}

	AX_CharacterSaveData GetDataByPlayerId(int playerId)
	{
		return GetData(GetPlayerUID(playerId));
	}

	// --------------------------------------------------------
	// Mark data dirty and write to disk
	// --------------------------------------------------------
	void SavePlayer(int playerId)
	{
		Save(GetPlayerUID(playerId));
	}

	// --------------------------------------------------------
	// Periodic save — call from a timer in AX_GameMode
	// --------------------------------------------------------
	void SaveAll()
	{
		foreach (string uid, AX_CharacterSaveData data : m_mCache)
		{
			if (data)
				Save(uid);
		}
		Print(string.Format("[AXIOM:Persistence] Periodic save — %1 records written.", m_mCache.Count()));
	}

	// --------------------------------------------------------
	// Checks if a player has gone through character creation
	// --------------------------------------------------------
	bool IsCharacterCreated(int playerId)
	{
		AX_CharacterSaveData data = GetDataByPlayerId(playerId);
		if (!data)
			return false;

		return !data.firstName.IsEmpty() && !data.characterClass.IsEmpty();
	}

	// --------------------------------------------------------
	// Internal — serialize to JSON file
	// --------------------------------------------------------
	protected void Save(string uid)
	{
		if (!m_mCache.Contains(uid))
			return;

		AX_CharacterSaveData data = m_mCache[uid];
		string path = SAVE_DIR + uid + ".json";

		FileHandle file = FileIO.OpenFile(path, FileMode.WRITE);
		if (!file)
		{
			Print(string.Format("[AXIOM:Persistence] ERROR — Could not write: %1", path), LogLevel.ERROR);
			return;
		}

		// Simple manual JSON serialization
		// In future: use JsonSerializer when available for the target API version
		string json = "{\n";
		json += string.Format("  \"playerUID\": \"%1\",\n", data.playerUID);
		json += string.Format("  \"firstName\": \"%1\",\n", data.firstName);
		json += string.Format("  \"lastName\": \"%1\",\n", data.lastName);
		json += string.Format("  \"characterClass\": \"%1\",\n", data.characterClass);
		json += string.Format("  \"factionId\": \"%1\",\n", data.factionId);
		json += string.Format("  \"strength\": %1,\n", data.strength);
		json += string.Format("  \"endurance\": %1,\n", data.endurance);
		json += string.Format("  \"charisma\": %1,\n", data.charisma);
		json += string.Format("  \"intelligence\": %1,\n", data.intelligence);
		json += string.Format("  \"hunger\": %1,\n", data.hunger);
		json += string.Format("  \"thirst\": %1,\n", data.thirst);
		json += string.Format("  \"currency\": %1,\n", data.currency);
		json += string.Format("  \"lastSeen\": \"%1\",\n", data.lastSeen);
		json += string.Format("  \"playtimeSeconds\": %1\n", data.playtimeSeconds);
		json += "}";

		file.WriteLine(json);
		FileIO.CloseFile(file);
	}

	// --------------------------------------------------------
	// Internal — deserialize from JSON file
	// Returns null if file doesn't exist
	// --------------------------------------------------------
	protected AX_CharacterSaveData Load(string uid)
	{
		string path = SAVE_DIR + uid + ".json";
		FileHandle file = FileIO.OpenFile(path, FileMode.READ);

		if (!file)
			return null;

		// Read all lines
		string raw, line;
		while (file.ReadLine(line) >= 0)
			raw += line;
		FileIO.CloseFile(file);

		// Parse — basic key extraction
		// TODO: Replace with JsonSerializer once integrated
		AX_CharacterSaveData data = new AX_CharacterSaveData();
		data.playerUID        = uid;
		data.firstName        = AX_JsonUtil.ExtractString(raw, "firstName");
		data.lastName         = AX_JsonUtil.ExtractString(raw, "lastName");
		data.characterClass   = AX_JsonUtil.ExtractString(raw, "characterClass");
		data.factionId        = AX_JsonUtil.ExtractString(raw, "factionId");
		data.strength         = AX_JsonUtil.ExtractInt(raw, "strength");
		data.endurance        = AX_JsonUtil.ExtractInt(raw, "endurance");
		data.charisma         = AX_JsonUtil.ExtractInt(raw, "charisma");
		data.intelligence     = AX_JsonUtil.ExtractInt(raw, "intelligence");
		data.hunger           = AX_JsonUtil.ExtractFloat(raw, "hunger");
		data.thirst           = AX_JsonUtil.ExtractFloat(raw, "thirst");
		data.currency         = AX_JsonUtil.ExtractInt(raw, "currency");
		data.lastSeen         = AX_JsonUtil.ExtractString(raw, "lastSeen");
		data.playtimeSeconds  = AX_JsonUtil.ExtractInt(raw, "playtimeSeconds");

		return data;
	}

	protected void UpdateLastSeen(string uid)
	{
		if (!m_mCache.Contains(uid))
			return;

		// Arma Reforger doesn't have a built-in date formatter — store epoch as string
		m_mCache[uid].lastSeen = System.GetTickCount().ToString();
	}

	// --------------------------------------------------------
	// Utility — get UID string from player ID
	// --------------------------------------------------------
	protected string GetPlayerUID(int playerId)
	{
		PlayerController pc = GetGame().GetPlayerManager().GetPlayerController(playerId);
		if (!pc)
			return string.Empty;

		return pc.GetPlayerId();
	}
}
