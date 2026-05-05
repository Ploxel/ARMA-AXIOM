// ============================================================
// AXIOM Framework — AX_SurvivalManager.c
// Manages hunger and thirst for all connected players.
// Runs a server-side tick; applies status effects on threshold.
// ============================================================

class AX_SurvivalConfig
{
	// How often (seconds) the needs tick runs
	float tickInterval = 60.0;

	// How much hunger/thirst decreases per tick (0–100 scale)
	float hungerDecayPerTick = 2.5;
	float thirstDecayPerTick = 4.0;

	// Threshold below which penalties begin
	float hungerWarningThreshold  = 25.0;
	float thirstWarningThreshold  = 25.0;
	float hungerCriticalThreshold = 10.0;
	float thirstCriticalThreshold = 10.0;

	// Damage per tick while critical (health points)
	float criticalDamagePerTick = 5.0;
}

class AX_SurvivalManager
{
	private static ref AX_SurvivalManager s_Instance;

	private ref AX_SurvivalConfig m_Config = new AX_SurvivalConfig();

	// Tick timer handle
	private ref ScriptCallQueue m_TickQueue;

	static AX_SurvivalManager GetInstance()
	{
		if (!s_Instance)
			s_Instance = new AX_SurvivalManager();
		return s_Instance;
	}

	void Initialize()
	{
		// TODO: load m_Config values from AX_Config JSON
		StartTick();
		Print(string.Format("[AXIOM:Survival] Initialized. Tick interval: %1s", m_Config.tickInterval));
	}

	// --------------------------------------------------------
	// Tick loop
	// --------------------------------------------------------
	protected void StartTick()
	{
		m_TickQueue = GetGame().GetCallqueue();
		if (m_TickQueue)
			m_TickQueue.CallLater(OnTick, m_Config.tickInterval * 1000, true);
	}

	protected void OnTick()
	{
		if (!Replication.IsServer())
			return;

		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm)
			return;

		array<int> players = new array<int>();
		pm.GetPlayers(players);

		foreach (int playerId : players)
		{
			ProcessPlayer(playerId);
		}
	}

	protected void ProcessPlayer(int playerId)
	{
		AX_CharacterSaveData data = AX_PersistenceManager.GetInstance().GetDataByPlayerId(playerId);
		if (!data)
			return;

		// Decay needs
		data.hunger = Math.Max(0.0, data.hunger - m_Config.hungerDecayPerTick);
		data.thirst = Math.Max(0.0, data.thirst - m_Config.thirstDecayPerTick);

		// Dispatch change events
		AX_EventBus.GetInstance().Dispatch(AX_Events.HUNGER_CHANGED);
		AX_EventBus.GetInstance().Dispatch(AX_Events.THIRST_CHANGED);

		// Check critical thresholds
		bool isCritical = false;

		if (data.hunger <= m_Config.hungerCriticalThreshold ||
			data.thirst <= m_Config.thirstCriticalThreshold)
		{
			isCritical = true;
			ApplyCriticalEffects(playerId, data);
		}
		else if (data.hunger <= m_Config.hungerWarningThreshold ||
				 data.thirst <= m_Config.thirstWarningThreshold)
		{
			// Warning — notify client
			AX_NetworkHandler.SendToClient(playerId, "SurvivalWarning",
				string.Format("{\"hunger\":%1,\"thirst\":%2}", data.hunger, data.thirst));
		}

		if (isCritical)
			AX_EventBus.GetInstance().Dispatch(AX_Events.NEEDS_CRITICAL);

		// Sync HUD
		AX_NetworkHandler.SendToClient(playerId, "SurvivalSync",
			string.Format("{\"hunger\":%1,\"thirst\":%2}", data.hunger, data.thirst));
	}

	protected void ApplyCriticalEffects(int playerId, AX_CharacterSaveData data)
	{
		// Apply damage to player entity
		IEntity playerEntity = GetGame().GetPlayerManager().GetPlayerControlledEntity(playerId);
		if (!playerEntity)
			return;

		DamageManagerComponent dmgMgr = DamageManagerComponent.Cast(
			playerEntity.FindComponent(DamageManagerComponent));

		if (dmgMgr)
		{
			// Apply bleed/starvation damage
			// Note: use HitZone targeting for full damage model integration
			Print(string.Format("[AXIOM:Survival] Critical needs — applying damage to player %1", playerId));
			// dmgMgr.DealDamage(...) — wire to Reforger damage API
		}
	}

	// --------------------------------------------------------
	// Public API — called by item consumption, etc.
	// --------------------------------------------------------
	void AddHunger(int playerId, float amount)
	{
		AX_CharacterSaveData data = AX_PersistenceManager.GetInstance().GetDataByPlayerId(playerId);
		if (!data)
			return;

		data.hunger = Math.Clamp(data.hunger + amount, 0.0, 100.0);
		AX_EventBus.GetInstance().Dispatch(AX_Events.HUNGER_CHANGED);
	}

	void AddThirst(int playerId, float amount)
	{
		AX_CharacterSaveData data = AX_PersistenceManager.GetInstance().GetDataByPlayerId(playerId);
		if (!data)
			return;

		data.thirst = Math.Clamp(data.thirst + amount, 0.0, 100.0);
		AX_EventBus.GetInstance().Dispatch(AX_Events.THIRST_CHANGED);
	}

	float GetHunger(int playerId)
	{
		AX_CharacterSaveData data = AX_PersistenceManager.GetInstance().GetDataByPlayerId(playerId);
		return data ? data.hunger : 0.0;
	}

	float GetThirst(int playerId)
	{
		AX_CharacterSaveData data = AX_PersistenceManager.GetInstance().GetDataByPlayerId(playerId);
		return data ? data.thirst : 0.0;
	}
}
