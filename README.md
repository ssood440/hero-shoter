# Relay / Sunbreak

Windows first-person hero shooter built in Unreal Engine 5.9 with C++.

The old browser prototype has been removed. All gameplay now lives in `RelayUE`.

## Play

Open `RelayUE/Play.cmd`. See `RelayUE/PLAY.txt` for controls, heroes, loadout, shop, duel rules, siege rules, and LAN setup.

## Source layout

- `RelayUE/Source/RelayUE/RelayCatalog.*` — data-driven heroes, weapons, abilities, talents, cards, and items
- `RelayUE/Source/RelayUE/RelayCombat.*` — server damage, healing, anti-heal, and ultimate charge
- `RelayUE/Source/RelayUE/RelayRunner.*` — pawn, movement, firing, loadout, shop, and hitscan rewind
- `RelayUE/Source/RelayUE/RelayGameState.*` — arena, packs, duel clock, and siege objective
- `RelayUE/Source/RelayUE/RelayGameMode.*` — 5v5 spawn, bots, and reconnect restore
- `RelayUE/Source/RelayUE/RelayController.*` — menu flow and local progression
- `RelayUE/Source/RelayUE/RelayHUD.*` — combat HUD, loadout, shop, and scoreboard

## Current slice

Playable now: 1v1 duel, 5v5 siege, solo bots, eight original heroes, ultimates, talents, cards, in-match shop, scoreboard, local XP, LAN, hitscan rewind, and basic reconnect restore.

Still later: matchmaking, accounts backend, internet relay, a compiled dedicated server on an engine that supports server targets, and authored art/audio.
