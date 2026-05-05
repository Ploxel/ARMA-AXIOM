// ============================================================
// AXIOM Framework — AX_GameMode.c
// Main GameMode component. Attach this to your World entity.
// Bootstraps all AXIOM systems in the correct order.
// ============================================================

[ComponentEditorProps(category: "AXIOM", description: "AXIOM Framework root component. Attach to GameMode entity.")]
class AX_GameModeComponentClass : ScriptComponentClass {}

class AX_GameModeComponent : ScriptComponent
{
	// --------------------------------------------------------
	// Inspector-exposed settings
	// --------------------------------------------------------
	[Attribute("AXIOM", UIWidgets.EditBox, "Framework instance name (for logging)")]
	protected string m_sInstanceName;

	[Attribute("1", UIWidgets.CheckBox, "Enable Economy system")]
	protected bool m_bEnableEconomy;

	[Attribute("1", UIWidgets.CheckBox, "Enable Survival system (hunger/thirst)")]
	protected bool m_bEnableSurvival;

	[Attribute("1", UIWidgets.CheckBox, "Enable Factions system")]
	protected bool m_bEnableFactions;

	[Attribute("1", UIWidgets.CheckBox, "Enable Social system (IC chat, commands)")]
	protected bool m_bEnableSocial;

	[Attribute("1", UIWidgets.CheckBox, "Enable World system (date/time, doors)")]
	protected bool m_bEnableWorld;

	[Attribute("1", UIWidgets.CheckBox, "Enable Admin system (logging, exploit prevention)")]
	protected bool m_bEnableAdmin;

	// --------------------------------------------------------
	// Lifecycle
	// --------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (!Replication.IsServer())
			return;

		Print(string.Format("╔══════════════════════════════╗"));
		Print(string.Format("║  AXIOM Framework v0.1.0      ║"));
		Print(string.Format("║  Booting: %1", m_sInstanceName));
		Print(string.Format("╚══════════════════════════════╝"));

		Bootstrap();
	}

	// --------------------------------------------------------
	// Bootstrap — loads configs and starts managers in order
	// --------------------------------------------------------
	protected void Bootstrap()
	{
		// 1. Config
		LoadConfigs();

		// 2. Persistence (must be first — everything depends on it)
		AX_PersistenceManager.GetInstance().Initialize();

		// 3. Character (depends on persistence)
		AX_CharacterManager.GetInstance().Initialize();

		// 4. Optional systems
		if (m_bEnableFactions)
			AX_FactionManager.GetInstance().Initialize();

		if (m_bEnableEconomy)
			AX_EconomyManager.GetInstance().Initialize();

		if (m_bEnableSurvival)
			AX_SurvivalManager.GetInstance().Initialize();

		if (m_bEnableSocial)
			AX_SocialManager.GetInstance().Initialize();

		if (m_bEnableWorld)
			AX_WorldManager.GetInstance().Initialize();

		if (m_bEnableAdmin)
			AX_AdminManager.GetInstance().Initialize();

		// 5. Exploit prevention always runs regardless of flags
		AX_ExploitGuard.GetInstance().Initialize();

		Print("[AXIOM] All systems online.");
		AX_EventBus.GetInstance().Dispatch(AX_Events.PLAYER_JOIN);	// Signal ready state
	}

	// --------------------------------------------------------
	// Load all config files
	// --------------------------------------------------------
	protected void LoadConfigs()
	{
		AX_Config cfg = AX_Config.GetInstance();

		cfg.Load(AX_ConfigPaths.CHARACTER_CLASSES, AX_ConfigKeys.CHARACTER_CLASSES);
		cfg.Load(AX_ConfigPaths.FACTIONS,          AX_ConfigKeys.FACTIONS);
		cfg.Load(AX_ConfigPaths.ECONOMY,           AX_ConfigKeys.ECONOMY);
		cfg.Load(AX_ConfigPaths.ITEMS,             AX_ConfigKeys.ITEMS);
		cfg.Load(AX_ConfigPaths.SURVIVAL,          AX_ConfigKeys.SURVIVAL);
		cfg.Load(AX_ConfigPaths.WORLD,             AX_ConfigKeys.WORLD);
		cfg.Load(AX_ConfigPaths.ADMIN,             AX_ConfigKeys.ADMIN);

		Print("[AXIOM] Configs loaded.");
	}

	// --------------------------------------------------------
	// Player connection hooks (called by Reforger's game mode)
	// --------------------------------------------------------
	void OnPlayerConnected(int playerId)
	{
		if (!Replication.IsServer())
			return;

		Print(string.Format("[AXIOM] Player connected: %1", playerId));
		AX_PersistenceManager.GetInstance().OnPlayerConnected(playerId);
		AX_ExploitGuard.GetInstance().RegisterPlayer(playerId);
	}

	void OnPlayerDisconnected(int playerId)
	{
		if (!Replication.IsServer())
			return;

		Print(string.Format("[AXIOM] Player disconnected: %1", playerId));
		AX_PersistenceManager.GetInstance().OnPlayerDisconnected(playerId);
		AX_ExploitGuard.GetInstance().UnregisterPlayer(playerId);
	}
}
