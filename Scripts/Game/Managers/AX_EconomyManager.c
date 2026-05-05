// ============================================================
// AXIOM Framework — AX_EconomyManager.c
// Currency, transactions, and player businesses.
// All transactions go through this manager — never modify
// currency directly on save data.
// ============================================================

enum AX_TransactionResult
{
	SUCCESS,
	INSUFFICIENT_FUNDS,
	INVALID_AMOUNT,
	PLAYER_NOT_FOUND,
	ANTI_EXPLOIT_REJECTED
}

class AX_Transaction
{
	int fromPlayerId;	// -1 = server/world
	int toPlayerId;		// -1 = server/world (sink)
	int amount;
	string reason;
	int timestamp;
}

class AX_EconomyManager
{
	private static ref AX_EconomyManager s_Instance;

	// Transaction log (in-memory, flushed to disk by AX_AdminManager)
	private ref array<ref AX_Transaction> m_aTransactionLog = new array<ref AX_Transaction>();

	// Max currency a player can hold (anti-exploit cap)
	private int m_iMaxCurrencyCap = 999999;

	// Max single transaction (anti-exploit)
	private int m_iMaxSingleTransaction = 50000;

	static AX_EconomyManager GetInstance()
	{
		if (!s_Instance)
			s_Instance = new AX_EconomyManager();
		return s_Instance;
	}

	void Initialize()
	{
		// TODO: load caps from AX_Config
		Print(string.Format("[AXIOM:Economy] Initialized. Cap: %1", m_iMaxCurrencyCap));
	}

	// --------------------------------------------------------
	// Core transaction API
	// --------------------------------------------------------

	// Give currency to a player (from server/world)
	AX_TransactionResult GiveCurrency(int playerId, int amount, string reason = "")
	{
		if (amount <= 0)
			return AX_TransactionResult.INVALID_AMOUNT;
		if (amount > m_iMaxSingleTransaction)
			return AX_TransactionResult.ANTI_EXPLOIT_REJECTED;

		AX_CharacterSaveData data = AX_PersistenceManager.GetInstance().GetDataByPlayerId(playerId);
		if (!data)
			return AX_TransactionResult.PLAYER_NOT_FOUND;

		int newBalance = data.currency + amount;
		if (newBalance > m_iMaxCurrencyCap)
			newBalance = m_iMaxCurrencyCap;

		data.currency = newBalance;
		LogTransaction(-1, playerId, amount, reason);

		AX_EventBus.GetInstance().Dispatch(AX_Events.CURRENCY_CHANGED);
		SyncCurrencyToClient(playerId);

		return AX_TransactionResult.SUCCESS;
	}

	// Take currency from a player (to server/world)
	AX_TransactionResult TakeCurrency(int playerId, int amount, string reason = "")
	{
		if (amount <= 0)
			return AX_TransactionResult.INVALID_AMOUNT;

		AX_CharacterSaveData data = AX_PersistenceManager.GetInstance().GetDataByPlayerId(playerId);
		if (!data)
			return AX_TransactionResult.PLAYER_NOT_FOUND;

		if (data.currency < amount)
			return AX_TransactionResult.INSUFFICIENT_FUNDS;

		data.currency -= amount;
		LogTransaction(playerId, -1, amount, reason);

		AX_EventBus.GetInstance().Dispatch(AX_Events.CURRENCY_CHANGED);
		SyncCurrencyToClient(playerId);

		return AX_TransactionResult.SUCCESS;
	}

	// Transfer between two players
	AX_TransactionResult Transfer(int fromPlayerId, int toPlayerId, int amount, string reason = "")
	{
		if (amount <= 0)
			return AX_TransactionResult.INVALID_AMOUNT;
		if (amount > m_iMaxSingleTransaction)
			return AX_TransactionResult.ANTI_EXPLOIT_REJECTED;

		AX_CharacterSaveData from = AX_PersistenceManager.GetInstance().GetDataByPlayerId(fromPlayerId);
		AX_CharacterSaveData to   = AX_PersistenceManager.GetInstance().GetDataByPlayerId(toPlayerId);

		if (!from || !to)
			return AX_TransactionResult.PLAYER_NOT_FOUND;
		if (from.currency < amount)
			return AX_TransactionResult.INSUFFICIENT_FUNDS;

		from.currency -= amount;
		to.currency    = Math.Min(to.currency + amount, m_iMaxCurrencyCap);

		LogTransaction(fromPlayerId, toPlayerId, amount, reason);
		AX_EventBus.GetInstance().Dispatch(AX_Events.TRANSACTION_COMPLETED);

		SyncCurrencyToClient(fromPlayerId);
		SyncCurrencyToClient(toPlayerId);

		return AX_TransactionResult.SUCCESS;
	}

	// --------------------------------------------------------
	// Queries
	// --------------------------------------------------------
	int GetBalance(int playerId)
	{
		AX_CharacterSaveData data = AX_PersistenceManager.GetInstance().GetDataByPlayerId(playerId);
		return data ? data.currency : 0;
	}

	bool CanAfford(int playerId, int amount)
	{
		return GetBalance(playerId) >= amount;
	}

	// --------------------------------------------------------
	// Helpers
	// --------------------------------------------------------
	protected void SyncCurrencyToClient(int playerId)
	{
		int balance = GetBalance(playerId);
		AX_NetworkHandler.SendToClient(playerId, "CurrencySync",
			string.Format("{\"balance\":%1}", balance));
	}

	protected void LogTransaction(int from, int to, int amount, string reason)
	{
		AX_Transaction tx = new AX_Transaction();
		tx.fromPlayerId = from;
		tx.toPlayerId   = to;
		tx.amount       = amount;
		tx.reason       = reason;
		tx.timestamp    = System.GetTickCount();

		m_aTransactionLog.Insert(tx);

		// Trim log to last 1000 entries in memory
		if (m_aTransactionLog.Count() > 1000)
			m_aTransactionLog.RemoveOrdered(0);

		// Also log to admin system
		AX_EventBus.GetInstance().Dispatch(AX_Events.LOG_ENTRY);
	}

	array<ref AX_Transaction> GetTransactionLog()
	{
		return m_aTransactionLog;
	}
}
