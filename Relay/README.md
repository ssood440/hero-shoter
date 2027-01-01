# Relay / Sunbreak

Open Play.html in Chrome or Edge. Click Deploy, use Esc to release the cursor. Pick a different role to start a fresh round. No server or installation is needed.

Balanced is the default. Performance disables shadows and particles and renders at 78% scale. High uses native resolution up to 1.6 device pixel ratio. Escape pauses the simulation and suspends audio. Close the tab to release resources. No services, network connections or startup tasks are required.

One human and nine local bots. Capture inside the gold ring, then escort the relay. Enemy presence blocks progress. A successful escort ends the round. At three minutes the side holding the relay wins, or capture progress decides if nobody owns it.

Kite has a fast rifle and close-range blast. Keel can absorb damage. Lumen heals allies within ten metres. Shift dashes, E triggers the role skill and Q restores team health and gives temporary armor. All weapons use hitscan. The bots have simplified kits.

## Next playtest

Measure frame times during full fights, adjust mouse sensitivity and FOV, compare directional changes and tracking while airborne. Check dash collisions and test cover for each role. Current bots can stack or get stuck. No matchmaking, networking, progression or saved settings.

## Multiplayer direction

Use UE5 C++ and Blueprints. Start from a separate Lyra test project. Prototype server-authoritative damage, predicted movement and ability costs with two clients and simulated latency before expanding the roster. Rebuild the movement and combat based on playtest results. Browser code will not import as Unreal gameplay code.

Three.js MIT license in LICENSE.txt.

