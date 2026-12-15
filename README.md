# Rampages GTA6

**1.0.1 | Build V49 | Windows x64 | Story mode**

Find a skull, walk through the pickup and beat the two-minute clock. Each of the 25 locations gives you one weapon and an objective. Complete all 25 to earn $1,000,000 in first-clear rewards.

## Installation

Tested on Vodka with game build 1.0.2.1 (1794606036) and ViceHook 0.6.1. Use offline story mode. Other builds and launchers have not been verified.

1. Close the game. Back up your story save and any existing Rampages.dat together.
2. Install ViceHook separately from https://github.com/0x000NULL/vicehook if needed.
3. Copy Rampages.asi into the same mods folder as ViceHook.dll. Replace the old ASI when upgrading and keep Rampages.dat.
4. Launch the game. Look for the Rampages v49 notification and skull icons on the map.

The game creates Rampages.dat in the mods folder. That folder needs to be writable. The ASI is the only file to install from this archive. No separate images, overlay or trainer menu are needed.

## Playing

A skull marks an unfinished location. A trophy marks a completed location. Approach on foot and walk within 1 meter of the pickup. If already inside, step back at least 2 meters and walk in again. Driving through it will not start a run.

| Challenge | Goal in 2 minutes | Radius from pickup |
| --- | --- | --- |
| Gang | 10 to 20 targets depending on the assigned weapon | 100 m |
| Vehicle | 15 vehicles | 150 m |

The HUD shows time, progress and distance to the edge. You get a warning in the last 20 meters. Crossing the boundary immediately fails the run. Death, loss of the assigned equipment or running out of time also ends it. Return to retry. Replays award no extra money.

The mod limits gang waves to five active targets. Only eligible kills count. Vehicle chains may miss credit if another actor destroys a vehicle. The mod attempts to return borrowed equipment and clean up its NPCs after each attempt. A win also attempts to clear pursuit and the search area, including any heat you had before the run.

## Keyboard controls

| Key | Action |
| --- | --- |
| B | Claim pending rewards or check the balance on foot within 5 meters. |
| G | Move a blocked pickup to your position on foot within 25 meters of both its current and original positions. This lasts for the current session. |
| H | Cycle the pickup between the skull models and the crate. |
| J | Cycle the crystal shell, light spiral and bare pickup. Unavailable effects may be skipped. |

Use H and J near an idle pickup. If a pickup is hard to see, try the crate or move to accessible ground and press G. Avoid reloading plugins during an active run or transfer.

## Rewards and saves

Each new clear pays $3,000 times your total number of first clears. The 25th adds a $25,000 bonus. The pending balance lives in Rampages.dat and does not appear as a pending entry in the phone app.

Press B to claim once BuckMe is available. The game determines how much the account accepts. Any unpaid remainder stays pending. If a transfer cannot be confirmed, claims pause to avoid duplicate payouts. Keep the ledger and check the bank balance before attempting recovery.

**Save the game after a successful claim.** Progress and pending credit are shared by story saves using the same mods folder. Loading an older story save does not roll back the ledger. Restore matching backups together.

## Troubleshooting and removal

- If no startup message appears, check the build number, the location of ViceHook.dll and ViceHook.log in the mods folder.
- If another mod also controls equipment, police or payouts, test without that mod first.
- Visual effects, NPC placement and heat cleanup can vary by location. All sites have automated configuration checks. A full playthrough on every supported setup has not been verified.
- To uninstall, close the game and remove Rampages.asi. Keep Rampages.dat to preserve completion and pending rewards.

This is an unofficial fan-made story-mode plugin. No game files are included. See THIRD-PARTY.txt for credits and license notices.

## Building from source

Use Windows x64 with Visual Studio Desktop development with C++, the Windows SDK and CMake 3.21 or newer. The ViceHook headers and import library are under vendor. The game and ViceHook runtime are separate.

Run the following command in PowerShell from this folder.

```powershell
./build.ps1
```

The script builds Release and runs the checks. Find the plugin at build/Release/Rampages.asi. For a manual build, use the commands below.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The build checks the objective tables, payout math, boundaries, pickup behavior, NPC bookkeeping and simulated heat records. Rendering, save persistence and police response still need in-game testing.
