// ============================================================
// AXIOM Framework — AX_CharacterManager.c
// Manages character classes, creation flow, and attributes.
// ============================================================

// --------------------------------------------------------
// Data classes loaded from config
// --------------------------------------------------------
class AX_CharacterClass
{
	string id;
	string displayName;
	string description;
	string factionRequired;		// Empty = available to all

	// Base attribute bonuses
	int bonusStrength;
	int bonusEndurance;
	int bonusCharisma;
	int bonusIntelligence;

	// Starting items (item IDs from Items config)
	ref array<string> startingItems;

	void AX_CharacterClass()
	{
		startingItems = new array<string>();
	}
}

class AX_CharacterManager
{
	private static ref AX_CharacterManager s_Instance;

	private ref array<ref AX_CharacterClass> m_aClasses = new array<ref AX_CharacterClass>();

	// Players currently in character creation flow
	private ref array<int> m_aCreatingCharacter = new array<int>();

	static AX_CharacterManager GetInstance()
	{
		if (!s_Instance)
			s_Instance = new AX_CharacterManager();
		return s_Instance;
	}

	void Initialize()
	{
		LoadClasses();
		Print(string.Format("[AXIOM:Character] Initialized. %1 classes loaded.", m_aClasses.Count()));
	}

	// --------------------------------------------------------
	// Character class registry
	// --------------------------------------------------------
	protected void LoadClasses()
	{
		// Classes are loaded from JSON config via AX_Config
		// For now, register defaults — these will be overridden by config
		RegisterDefaultClasses();
	}

	protected void RegisterDefaultClasses()
	{
		AX_CharacterClass civilian = new AX_CharacterClass();
		civilian.id             = "civilian";
		civilian.displayName    = "Civilian";
		civilian.description    = "An ordinary citizen trying to survive.";
		civilian.bonusCharisma  = 2;
		m_aClasses.Insert(civilian);

		AX_CharacterClass medic = new AX_CharacterClass();
		medic.id                 = "medic";
		medic.displayName        = "Medic";
		medic.description        = "Trained in first aid and emergency care.";
		medic.bonusIntelligence  = 3;
		medic.bonusEndurance     = 1;
		m_aClasses.Insert(medic);

		AX_CharacterClass soldier = new AX_CharacterClass();
		soldier.id              = "soldier";
		soldier.displayName     = "Soldier";
		soldier.description     = "Combat-trained and mission-focused.";
		soldier.bonusStrength   = 3;
		soldier.bonusEndurance  = 2;
		m_aClasses.Insert(soldier);

		AX_CharacterClass merchant = new AX_CharacterClass();
		merchant.id             = "merchant";
		merchant.displayName    = "Merchant";
		merchant.description    = "Trader with a nose for profit.";
		merchant.bonusCharisma  = 3;
		merchant.bonusIntelligence = 2;
		m_aClasses.Insert(merchant);
	}

	array<ref AX_CharacterClass> GetAllClasses()
	{
		return m_aClasses;
	}

	AX_CharacterClass GetClassById(string id)
	{
		foreach (AX_CharacterClass c : m_aClasses)
		{
			if (c.id == id)
				return c;
		}
		return null;
	}

	// --------------------------------------------------------
	// Character creation flow
	// --------------------------------------------------------

	// Called when a new player needs to create a character
	void BeginCharacterCreation(int playerId)
	{
		if (m_aCreatingCharacter.Find(playerId) != -1)
			return;

		m_aCreatingCharacter.Insert(playerId);

		// Signal client to show character creator UI
		// RPC call to client handled by AX_NetworkHandler
		AX_NetworkHandler.SendToClient(playerId, "ShowCharacterCreator", "");
	}

	bool IsCreatingCharacter(int playerId)
	{
		return m_aCreatingCharacter.Find(playerId) != -1;
	}

	// Called by client RPC when form is submitted
	bool FinalizeCharacterCreation(int playerId, string firstName, string lastName, string classId)
	{
		// Validate
		if (firstName.Length() < 2 || firstName.Length() > 32)
			return false;
		if (lastName.Length() < 2 || lastName.Length() > 32)
			return false;

		AX_CharacterClass charClass = GetClassById(classId);
		if (!charClass)
			return false;

		// Apply to persistence
		AX_CharacterSaveData data = AX_PersistenceManager.GetInstance().GetDataByPlayerId(playerId);
		if (!data)
			return false;

		data.firstName      = firstName;
		data.lastName       = lastName;
		data.characterClass = classId;

		// Apply class base attributes
		data.strength     = 10 + charClass.bonusStrength;
		data.endurance    = 10 + charClass.bonusEndurance;
		data.charisma     = 10 + charClass.bonusCharisma;
		data.intelligence = 10 + charClass.bonusIntelligence;

		// Remove from creation queue
		int idx = m_aCreatingCharacter.Find(playerId);
		if (idx != -1)
			m_aCreatingCharacter.Remove(idx);

		// Persist immediately
		AX_PersistenceManager.GetInstance().SavePlayer(playerId);

		// Dispatch event
		AX_EventBus.GetInstance().Dispatch(AX_Events.CHARACTER_CREATED);

		Print(string.Format("[AXIOM:Character] Character created — %1 %2 (%3) for player %4",
			firstName, lastName, classId, playerId));

		return true;
	}

	// --------------------------------------------------------
	// Attribute helpers
	// --------------------------------------------------------
	int GetAttribute(int playerId, string attribute)
	{
		AX_CharacterSaveData data = AX_PersistenceManager.GetInstance().GetDataByPlayerId(playerId);
		if (!data)
			return 0;

		switch (attribute)
		{
			case "strength":     return data.strength;
			case "endurance":    return data.endurance;
			case "charisma":     return data.charisma;
			case "intelligence": return data.intelligence;
		}
		return 0;
	}

	string GetFullName(int playerId)
	{
		AX_CharacterSaveData data = AX_PersistenceManager.GetInstance().GetDataByPlayerId(playerId);
		if (!data || data.firstName.IsEmpty())
			return "Unknown";

		return data.firstName + " " + data.lastName;
	}
}
