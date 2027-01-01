# Relay UE | Sunbreak 0.5

See PLAY.txt for match rules, heroes, loadout, shop, LAN setup and controls. The game supports a two-player duel and a 5v5 siege with bots filling empty seats. Heroes, weapons, abilities, talents, cards and shop items are data-driven in C++.

## Windows development

Run Play.cmd for the development game. Build.cmd compiles the editor module. Open RelayUE.uproject to edit. The Entry level is empty before Play because ARelayState generates the arena locally on both machines. Server authority handles damage, ammo, regeneration, pickups, ultimates, scoring, shop purchases and hitscan rewind. The menu uses Slate.

Package.cmd creates a Shipping build in Release/Windows. Copy PLAY.txt into that folder before archiving. The scripts default to Unreal Engine 5.9 in %USERPROFILE%\Epic Games\UE_5.9. Set UE_ROOT to override.

A dedicated-server target is in Source/RelayUEServer.Target.cs. This installed UE 5.9 distribution reports that server targets are not supported, so the editor and game targets remain the playable path. Listen-server LAN still works. Matchmaking, accounts, and internet relay are not included.

## Loopback check

Use two editor game processes with -game -DuelCheck -multihome=127.0.0.1. Add -TestHost to the first. Start the second once the first listens on UDP 7777. The development-only fixture invokes menu actions, locks Kite, moves the players to firing range, exchanges shots and exercises both packs. Inspect CHECK and RELAY log lines and close both sessions. This fixture is compiled out of Shipping.
