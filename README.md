# AXIOM Framework

> A modular, open-source roleplay framework for Arma Reforger.

AXIOM is designed to be the foundation you build your gamemode on top of — not a gamemode itself. Inspired by the architecture of HELIX (Garry's Mod), every system is a self-contained module with a clean public API. Disable what you don't need, extend what you do.

---

## Features

| System | Status | Description |
|---|---|---|
| Core / Event Bus | 🟡 WIP | Bootstrap, config loader, global event dispatcher |
| Persistence | 🟡 WIP | JSON-based server-side character & inventory storage |
| Networking | 🟡 WIP | Secure RPC wrappers, authority model, exploit prevention |
| Character | 🟡 WIP | Creator UI, classes, attributes |
| Factions | 🟡 WIP | Whitelist, ranks, permissions per faction |
| Economy | 🟡 WIP | Currency, transactions, player businesses |
| Survival | 🟡 WIP | Hunger, thirst, needs decay, status effects |
| Social | 🟡 WIP | In-character chatbox, chat commands, notifications |
| World | 🟡 WIP | Networked date & time, door ownership, zones |
| Admin | 🟡 WIP | Persistent logging, permission levels, exploit flags |
| UI Framework | 🟡 WIP | Animations, toast notifications, modal system |

---

## Architecture

```
AXIOM/
├── Scripts/
│   └── Game/
│       ├── Core/           ← Bootstrap, EventBus, Config
│       ├── Managers/       ← Singleton managers (one per system)
│       ├── Components/     ← Entity components (attach to players/objects)
│       ├── Systems/        ← Business logic per feature
│       │   ├── Character/
│       │   ├── Economy/
│       │   ├── Factions/
│       │   ├── Survival/
│       │   ├── Social/
│       │   ├── World/
│       │   └── Admin/
│       ├── UI/             ← Layouts, components, animations
│       ├── Network/        ← RPC definitions and handlers
│       └── Utils/          ← Shared utilities
├── Configs/                ← JSON config files (classes, factions, items...)
└── Docs/                   ← Developer documentation
```

### Core principles

- **Server-authoritative:** Clients send *intentions* via RPC. The server validates and applies. Clients never set values directly.
- **Modular:** Each system exposes a clean interface. You can disable Economy without touching Character or Factions.
- **Hook-based extensibility:** AXIOM exposes lifecycle hooks (`AXIOM_OnPlayerJoin`, `AXIOM_OnCharacterCreated`, etc.) so gamemodes never need to modify core files.
- **Minimal magic:** No global state outside of registered managers. Everything is explicit.

---

## Getting Started

1. Clone this repository into your Arma Reforger mods folder.
2. Open the Workbench and add AXIOM as a dependency.
3. In your gamemode's World entity, add `AXIOM_GameModeComponent`.
4. Create your config files in `Configs/` based on the provided templates.
5. Hook into AXIOM events to build your gamemode logic.

See `Docs/GettingStarted.md` for a full walkthrough.

---

## Contributing

Pull requests welcome. Please read `Docs/Contributing.md` before submitting.

---

## License

MIT — see `LICENSE`.
