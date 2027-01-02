# Relay UE | Sunbreak 0.6.0

See PLAY.txt for match rules, heroes, loadout, shop, LAN setup and controls. The game supports a two-player duel and a 5v5 siege with bots filling empty seats. Heroes, weapons, abilities, talents, cards and shop items are data-driven in C++.

## Windows development

Run Play.cmd for the development game. Build.cmd compiles the editor module. Open RelayUE.uproject to edit. The Entry level is empty before Play because ARelayState generates the arena locally on both machines. Server authority handles damage, ammo, regeneration, pickups, ultimates, scoring, shop purchases and hitscan rewind. The menu uses Slate.

Package.cmd creates a Shipping build in Release/Windows. Set RELAY_ARCHIVE to an empty output directory to override Release. Copy PLAY.txt to Windows/START-HERE.txt before archiving. The scripts default to Unreal Engine 5.9 in %USERPROFILE%\Epic Games\UE_5.9. Set UE_ROOT to override.

A dedicated-server target is in Source/RelayUEServer.Target.cs. This installed UE 5.9 distribution reports that server targets are not supported, so the editor and game targets remain the playable path. Listen-server LAN still works. Epic sign-in and EOS P2P rooms are available in configured builds.

## Loopback check

Use two editor game processes with -game -DuelCheck -multihome=127.0.0.1. Add -TestHost to the first. Start the second once the first listens on UDP 7777. The development-only fixture invokes menu actions, uses the automatic carbine loadout, moves the players to firing range, exchanges shots and exercises both packs. Inspect CHECK and RELAY log lines and close both sessions. This fixture is compiled out of Shipping.

## Private online builds

For development, run Build.cmd then PlayOnline.ps1 in PowerShell. For private Shipping builds, place the SunbreakWindows untrusted GameClient credential in Windows/RelayUE/Binaries/Win64/SunbreakWindows.client as plain text without a BOM before zipping the Windows folder contents. The credential is extractable by recipients. Never package a privileged credential or commit this file. Without it the build still supports solo and LAN. Use two eligible Epic accounts to test online host, join and reconnect.

Use -CheckLeave on the development DuelCheck guest to exercise resume, leave and rejoin.
