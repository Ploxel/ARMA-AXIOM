// ============================================================
// AXIOM Framework — AX_EventBus.c
// Global event dispatcher. Systems communicate through events,
// never by calling each other directly.
// ============================================================

class AX_EventPayload
{
	// Base class — extend for typed payloads
}

class AX_EventHandler
{
	private string m_sEventName;
	private Managed m_pOwner;		// Weak reference to owner for auto-cleanup

	void AX_EventHandler(string eventName, Managed owner)
	{
		m_sEventName = eventName;
		m_pOwner = owner;
	}

	string GetEventName() { return m_sEventName; }
	Managed GetOwner()    { return m_pOwner; }

	// Override in subclass
	void Invoke(AX_EventPayload payload) {}
}

// Typed handler — usage: new AX_TypedEventHandler<MyPayload>(owner, callback)
// Enforcer Script doesn't support generics fully; use AX_EventHandler subtypes per event.

class AX_EventBus
{
	private static ref AX_EventBus s_Instance;

	private ref map<string, ref array<ref AX_EventHandler>> m_mHandlers = new map<string, ref array<ref AX_EventHandler>>();

	// --------------------------------------------------------
	// Singleton access
	// --------------------------------------------------------
	static AX_EventBus GetInstance()
	{
		if (!s_Instance)
			s_Instance = new AX_EventBus();
		return s_Instance;
	}

	// --------------------------------------------------------
	// Register a handler for an event
	// --------------------------------------------------------
	void Subscribe(string eventName, AX_EventHandler handler)
	{
		if (!m_mHandlers.Contains(eventName))
			m_mHandlers.Insert(eventName, new array<ref AX_EventHandler>());

		m_mHandlers[eventName].Insert(handler);
	}

	// --------------------------------------------------------
	// Unsubscribe all handlers owned by a given object
	// --------------------------------------------------------
	void Unsubscribe(string eventName, Managed owner)
	{
		if (!m_mHandlers.Contains(eventName))
			return;

		array<ref AX_EventHandler> handlers = m_mHandlers[eventName];

		for (int i = handlers.Count() - 1; i >= 0; i--)
		{
			if (handlers[i].GetOwner() == owner)
				handlers.Remove(i);
		}
	}

	// --------------------------------------------------------
	// Dispatch an event to all registered handlers
	// --------------------------------------------------------
	void Dispatch(string eventName, AX_EventPayload payload = null)
	{
		if (!m_mHandlers.Contains(eventName))
			return;

		array<ref AX_EventHandler> handlers = m_mHandlers[eventName];

		foreach (AX_EventHandler handler : handlers)
		{
			if (handler)
				handler.Invoke(payload);
		}
	}
}

// --------------------------------------------------------
// Predefined event name constants
// Add new events here as systems are developed.
// --------------------------------------------------------
class AX_Events
{
	// Lifecycle
	static const string PLAYER_JOIN             = "AXIOM_OnPlayerJoin";
	static const string PLAYER_LEAVE            = "AXIOM_OnPlayerLeave";
	static const string PLAYER_SPAWNED          = "AXIOM_OnPlayerSpawned";

	// Character
	static const string CHARACTER_CREATED       = "AXIOM_OnCharacterCreated";
	static const string CHARACTER_LOADED        = "AXIOM_OnCharacterLoaded";
	static const string CHARACTER_CLASS_CHANGED = "AXIOM_OnCharacterClassChanged";

	// Survival
	static const string HUNGER_CHANGED          = "AXIOM_OnHungerChanged";
	static const string THIRST_CHANGED          = "AXIOM_OnThirstChanged";
	static const string NEEDS_CRITICAL          = "AXIOM_OnNeedsCritical";

	// Economy
	static const string CURRENCY_CHANGED        = "AXIOM_OnCurrencyChanged";
	static const string TRANSACTION_COMPLETED   = "AXIOM_OnTransactionCompleted";

	// Social
	static const string CHAT_MESSAGE_IC         = "AXIOM_OnChatMessageIC";
	static const string CHAT_COMMAND            = "AXIOM_OnChatCommand";
	static const string NOTIFICATION_SENT       = "AXIOM_OnNotificationSent";

	// Factions
	static const string FACTION_JOINED          = "AXIOM_OnFactionJoined";
	static const string FACTION_LEFT            = "AXIOM_OnFactionLeft";

	// World
	static const string DOOR_INTERACTED         = "AXIOM_OnDoorInteracted";
	static const string DATE_TIME_UPDATED       = "AXIOM_OnDateTimeUpdated";

	// Admin
	static const string EXPLOIT_DETECTED       = "AXIOM_OnExploitDetected";
	static const string LOG_ENTRY               = "AXIOM_OnLogEntry";
}
