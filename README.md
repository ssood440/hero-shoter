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

## 0.6.0 private playtest

The current build uses Kite and the carbine for everyone. Champion and loadout selection are hidden. Duel and Siege support bots, LAN and Epic Online Services rooms. Escape opens Resume or Leave Match. The HUD displays FPS, ping and packet loss. See RelayUE/PLAY.txt for controls.

Use RelayUE/Build.cmd before PlayOnline.ps1 for development. See RelayUE/README.md for private Windows packaging. The game uses a player-hosted listen server. A dedicated server and public matchmaking remain future work.
