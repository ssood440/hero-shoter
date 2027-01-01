# Relay UE | Sunbreak 0.3

See PLAY.txt for match rules, LAN setup and controls. The current game mode is a two-player duel. The earlier objective tests refer to the retired solo prototype.

## Windows development

Run Play.cmd for the development game. Build.cmd compiles the editor module. Open RelayUE.uproject to edit. The Entry level is empty before Play because ARelayState generates the arena locally on both machines. Server authority handles damage, ammo, regeneration, pickups and scoring. The menu uses Slate.

Package.cmd creates a Shipping build in Release/Windows. Copy PLAY.txt into that folder before archiving. The scripts default to Unreal Engine 5.9 in %USERPROFILE%\Epic Games\UE_5.9. Set UE_ROOT to override.

## Loopback check

Use two editor game processes with -game -DuelCheck -multihome=127.0.0.1. Add -TestHost to the first. Start the second once the first listens on UDP 7777. The development-only fixture invokes menu actions, moves the players to firing range, exchanges shots and exercises both packs. Inspect CHECK and DUEL log lines and close both sessions. This fixture is compiled out of Shipping.
