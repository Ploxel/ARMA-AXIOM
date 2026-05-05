// ============================================================
// AXIOM Framework — AX_FactionManager.c
// Factions with ranks, permissions, and whitelisting.
// ============================================================

class AX_FactionRank
{
	string id;
	string displayName;
	int level;				// Higher = more authority
	ref array<string> permissions;

	void AX_FactionRank()
	{
		permissions = new array<string>();
	}

	bool HasPermission(string perm)
	{
		return permissions.Find(perm) != -1;
	}
}

class AX_Faction
{
	string id;
	string displayName;
	string description;
	bool isWhitelisted;		// If true, players must be added by admin

	ref array<ref AX_FactionRank> ranks;
	ref array<string> memberUIDs;

	void AX_Faction()
	{
		ranks      = new array<ref AX_FactionRank>();
		memberUIDs = new array<string>();
	}

	AX_FactionRank GetRankById(string rankId)
	{
		foreach (AX_FactionRank rank : ranks)
		{
			if (rank.id == rankId)
				return rank;
		}
		return null;
	}

	AX_FactionRank GetLowestRank()
	{
		AX_FactionRank lowest = null;
		foreach (AX_FactionRank rank : ranks)
		{
			if (!lowest || rank.level < lowest.level)
				lowest = rank;
		}
		return lowest;
	}
}

class AX_FactionManager
{
	private static ref AX_FactionManager s_Instance;

	private ref map<string, ref AX_Faction> m_mFactions = new map<string, ref AX_Faction>();

	// playerUID -> factionId
	private ref map<string, string> m_mPlayerFactions = new map<string, string>();

	// playerUID -> rankId within their faction
	private ref map<string, string> m_mPlayerRanks = new map<string, string>();

	static AX_FactionManager GetInstance()
	{
		if (!s_Instance)
			s_Instance = new AX_FactionManager();
		return s_Instance;
	}

	void Initialize()
	{
		RegisterDefaultFactions();
		Print(string.Format("[AXIOM:Factions] Initialized. %1 factions loaded.", m_mFactions.Count()));
	}

	// --------------------------------------------------------
	// Faction registry
	// --------------------------------------------------------
	void RegisterFaction(AX_Faction faction)
	{
		if (!faction || faction.id.IsEmpty())
			return;

		m_mFactions.Insert(faction.id, faction);
	}

	AX_Faction GetFaction(string factionId)
	{
		if (!m_mFactions.Contains(factionId))
			return null;
		return m_mFactions[factionId];
	}

	array<string> GetAllFactionIds()
	{
		array<string> ids = new array<string>();
		foreach (string id, AX_Faction f : m_mFactions)
			ids.Insert(id);
		return ids;
	}

	// --------------------------------------------------------
	// Membership
	// --------------------------------------------------------
	bool AddPlayerToFaction(string playerUID, string factionId, string rankId = "")
	{
		AX_Faction faction = GetFaction(factionId);
		if (!faction)
			return false;

		// Remove from current faction first
		RemovePlayerFromFaction(playerUID);

		faction.memberUIDs.Insert(playerUID);
		m_mPlayerFactions.Insert(playerUID, factionId);

		// Assign rank
		string assignedRank = rankId;
		if (assignedRank.IsEmpty())
		{
			AX_FactionRank lowest = faction.GetLowestRank();
			if (lowest)
				assignedRank = lowest.id;
		}
		m_mPlayerRanks.Insert(playerUID, assignedRank);

		AX_EventBus.GetInstance().Dispatch(AX_Events.FACTION_JOINED);
		Print(string.Format("[AXIOM:Factions] %1 joined faction %2 with rank %3",
			playerUID, factionId, assignedRank));

		return true;
	}

	void RemovePlayerFromFaction(string playerUID)
	{
		if (!m_mPlayerFactions.Contains(playerUID))
			return;

		string factionId = m_mPlayerFactions[playerUID];
		AX_Faction faction = GetFaction(factionId);

		if (faction)
		{
			int idx = faction.memberUIDs.Find(playerUID);
			if (idx != -1)
				faction.memberUIDs.Remove(idx);
		}

		m_mPlayerFactions.Remove(playerUID);
		m_mPlayerRanks.Remove(playerUID);

		AX_EventBus.GetInstance().Dispatch(AX_Events.FACTION_LEFT);
	}

	string GetPlayerFactionId(string playerUID)
	{
		if (!m_mPlayerFactions.Contains(playerUID))
			return string.Empty;
		return m_mPlayerFactions[playerUID];
	}

	AX_FactionRank GetPlayerRank(string playerUID)
	{
		if (!m_mPlayerRanks.Contains(playerUID) || !m_mPlayerFactions.Contains(playerUID))
			return null;

		AX_Faction faction = GetFaction(m_mPlayerFactions[playerUID]);
		if (!faction)
			return null;

		return faction.GetRankById(m_mPlayerRanks[playerUID]);
	}

	bool PlayerHasPermission(string playerUID, string permission)
	{
		AX_FactionRank rank = GetPlayerRank(playerUID);
		if (!rank)
			return false;
		return rank.HasPermission(permission);
	}

	// --------------------------------------------------------
	// Default factions
	// --------------------------------------------------------
	protected void RegisterDefaultFactions()
	{
		// Civilian
		AX_Faction civilian = new AX_Faction();
		civilian.id           = "civilian";
		civilian.displayName  = "Civilian";
		civilian.description  = "The general population.";
		civilian.isWhitelisted = false;

		AX_FactionRank civRank = new AX_FactionRank();
		civRank.id          = "citizen";
		civRank.displayName = "Citizen";
		civRank.level       = 1;
		civilian.ranks.Insert(civRank);
		RegisterFaction(civilian);
	}
}
