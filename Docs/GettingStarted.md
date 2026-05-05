# AXIOM — Getting Started

## Prerequisites

- Arma Reforger with the Workbench installed
- Basic familiarity with Enforcer Script (Reforger's scripting language)

---

## Installation

1. Clone the repository into your Arma Reforger mods directory:
   ```
   %LOCALAPPDATA%\Bohemia Interactive\ArmaReforger\mods\AXIOM
   ```

2. Open the Workbench and create a new mod that depends on AXIOM.

3. In your World entity's game mode settings, add `AX_GameModeComponent` as a component.

---

## First Boot

When the server starts, AXIOM will:

1. Load all JSON configs from `$profile:AXIOM/Configs/`
2. Initialize the Persistence Manager (creates the `Data/` directory)
3. Initialize each enabled system in order
4. Begin listening for player connections

Check the server console for `[AXIOM]` log entries. A successful boot looks like:

```
╔══════════════════════════════╗
║  AXIOM Framework v0.1.0      ║
║  Booting: AXIOM              ║
╚══════════════════════════════╝
[AXIOM:Config] Loaded config: Characters/classes.json
[AXIOM:Config] Loaded config: Factions/factions.json
...
[AXIOM:Persistence] Initialized. Save dir: $profile:AXIOM/Data/
[AXIOM:Character] Initialized. 4 classes loaded.
[AXIOM:Factions] Initialized. 3 factions loaded.
[AXIOM:Economy] Initialized. Cap: 999999
[AXIOM:Survival] Initialized. Tick interval: 60s
[AXIOM:Social] Initialized. 5 commands registered.
[AXIOM:World] Initialized. Time scale: 4x
[AXIOM:Admin] Initialized.
[AXIOM:ExploitGuard] Initialized.
[AXIOM] All systems online.
```

---

## Building on AXIOM

### Listening to events

All AXIOM systems communicate via `AX_EventBus`. To react to a character being created:

```c
class MyGameMode
{
    void Initialize()
    {
        // Subscribe to the character created event
        AX_CharacterCreatedHandler handler = new AX_CharacterCreatedHandler(this);
        AX_EventBus.GetInstance().Subscribe(AX_Events.CHARACTER_CREATED, handler);
    }
}

class AX_CharacterCreatedHandler : AX_EventHandler
{
    private MyGameMode m_Owner;

    void AX_CharacterCreatedHandler(MyGameMode owner)
    {
        super(AX_Events.CHARACTER_CREATED, owner);
        m_Owner = owner;
    }

    override void Invoke(AX_EventPayload payload)
    {
        // Your logic here
        Print("A new character was created!");
    }
}
```

### Adding a chat command

```c
class MyCustomCommand : AX_ChatCommand
{
    void MyCustomCommand()
    {
        super("/hello", "Say hello to everyone.");
    }

    override void Execute(int playerId, array<string> args)
    {
        string name = AX_CharacterManager.GetInstance().GetFullName(playerId);
        AX_SocialManager.GetInstance().BroadcastNotification(
            name + " says hello!", AX_NotificationType.INFO);
    }
}

// Register it during your gamemode's init:
AX_SocialManager.GetInstance().RegisterCommand(new MyCustomCommand());
```

### Giving a player currency

```c
// Always go through AX_EconomyManager — never edit save data directly
AX_TransactionResult result = AX_EconomyManager.GetInstance().GiveCurrency(
    playerId, 100, "Quest reward");

if (result == AX_TransactionResult.SUCCESS)
{
    AX_SocialManager.GetInstance().SendNotification(
        playerId, "You received ₡100!", AX_NotificationType.SUCCESS);
}
```

---

## Configuration

All configs live in `Configs/`. Edit JSON files to customize:

| File | Controls |
|---|---|
| `Characters/classes.json` | Character classes, starting items, attribute bonuses |
| `Factions/factions.json` | Factions, ranks, permissions |
| `Economy/economy.json` | Currency name, caps, starting balance |
| `Survival/survival.json` | Hunger/thirst decay rates, damage thresholds |

Config is loaded once on server boot. Restart the server to apply changes.

---

## File structure reference

```
$profile:AXIOM/
├── Data/           ← Player save files (UID.json)
└── Logs/           ← Server logs (AXIOM_<timestamp>.log)
```

---

## Next steps

- See `Docs/Systems.md` for a full API reference per system.
- See `Docs/Contributing.md` to contribute to AXIOM.
