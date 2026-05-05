// ============================================================
// AXIOM Framework — AX_Config.c
// Loads and caches JSON config files from the Configs/ folder.
// All systems read their settings through this class.
// ============================================================

class AX_Config
{
	private static ref AX_Config s_Instance;

	// Cached raw JSON strings per config key
	private ref map<string, string> m_mCache = new map<string, string>();

	static AX_Config GetInstance()
	{
		if (!s_Instance)
			s_Instance = new AX_Config();
		return s_Instance;
	}

	// --------------------------------------------------------
	// Load a config file by path relative to mod root.
	// Returns true on success.
	// --------------------------------------------------------
	bool Load(string configPath, string cacheKey)
	{
		FileHandle file = FileIO.OpenFile(configPath, FileMode.READ);
		if (!file)
		{
			Print(string.Format("[AXIOM:Config] ERROR — Could not open config: %1", configPath), LogLevel.ERROR);
			return false;
		}

		string raw, line;
		while (file.ReadLine(line) >= 0)
			raw += line + "\n";

		FileIO.CloseFile(file);
		m_mCache.Insert(cacheKey, raw);

		Print(string.Format("[AXIOM:Config] Loaded config: %1 -> key '%2'", configPath, cacheKey));
		return true;
	}

	// --------------------------------------------------------
	// Retrieve raw JSON string by cache key
	// --------------------------------------------------------
	string GetRaw(string cacheKey)
	{
		if (!m_mCache.Contains(cacheKey))
		{
			Print(string.Format("[AXIOM:Config] WARNING — Config key not found: %1", cacheKey), LogLevel.WARNING);
			return string.Empty;
		}
		return m_mCache[cacheKey];
	}

	bool HasKey(string cacheKey)
	{
		return m_mCache.Contains(cacheKey);
	}

	// --------------------------------------------------------
	// Clear cache (useful on mission restart)
	// --------------------------------------------------------
	void ClearCache()
	{
		m_mCache.Clear();
		Print("[AXIOM:Config] Cache cleared.");
	}
}

// --------------------------------------------------------
// Config key constants — used across all systems
// --------------------------------------------------------
class AX_ConfigKeys
{
	static const string CHARACTER_CLASSES  = "CharacterClasses";
	static const string FACTIONS           = "Factions";
	static const string ECONOMY            = "Economy";
	static const string ITEMS              = "Items";
	static const string SURVIVAL           = "Survival";
	static const string WORLD              = "World";
	static const string ADMIN              = "Admin";
}

// --------------------------------------------------------
// Config paths — relative to mod root
// --------------------------------------------------------
class AX_ConfigPaths
{
	static const string CHARACTER_CLASSES  = "$profile:AXIOM/Configs/Characters/classes.json";
	static const string FACTIONS           = "$profile:AXIOM/Configs/Factions/factions.json";
	static const string ECONOMY            = "$profile:AXIOM/Configs/Economy/economy.json";
	static const string ITEMS              = "$profile:AXIOM/Configs/Items/items.json";
	static const string SURVIVAL           = "$profile:AXIOM/Configs/Survival/survival.json";
	static const string WORLD              = "$profile:AXIOM/Configs/World/world.json";
	static const string ADMIN              = "$profile:AXIOM/Configs/Admin/admin.json";
}
