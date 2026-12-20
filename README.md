<img width="1672" height="941" alt="exec-b664ff2e-310b-4bc9-9aed-9fd80755a23b" src="https://github.com/user-attachments/assets/da2a2bcc-1183-4caa-915e-107237d0f798" />
## Rampages GTA6

**1.3.0 | Build V75 | Windows x64 | Story mode**

Find a skull, walk through the pickup and beat the two-minute clock. Each of the 25 locations gives you one weapon and an objective. With default settings, complete all 25 to earn $1,000,000 in first-clear rewards. Earn gold at all 25 for another $1,000,000.

## Installation

Use offline story mode on Vodka with game build 1.0.2.1 (1794606036). ViceHook 0.16.0 is recommended for the full HUD and moving markers. V75 passed automated checks. The new gang markers still need in-game verification.

1. Close the game. Back up your story save and any existing Rampages.dat together.
2. Install ViceHook separately from https://github.com/0x000NULL/vicehook if needed.
3. Copy Rampages.asi into the same mods folder as ViceHook.dll. Replace the old ASI when upgrading and keep Rampages.dat.
4. Launch the game. Look for the Rampages ready notification (V75) and skull icons on the map.

The game creates Rampages.dat in the mods folder. That folder needs to be writable. Copy Rampages-Gold.wav beside the ASI for the all-gold fanfare. Without it, the Windows chime is used. Rampages.ini is optional. Enable ViceHook's overlay for the timer, pickup prompts, stats and results. No separate image pack is needed.

## Playing

A skull marks an unfinished location. A trophy marks a completed location. Approach on foot to see the floating mission card above the skull. Walk within 1 meter of the pickup. If already inside, step back at least 2 meters and walk in again. Driving through it will not start a run.

| Challenge | Goal in 2 minutes | Radius from pickup |
| --- | --- | --- |
| Gang | 10 to 20 targets depending on the assigned weapon | 100 m |
| Vehicle | 15 vehicles | 150 m |

The HUD shows time, progress, the Gold countdown and distance to the edge. Results show why a run failed or how fast to replay for Gold. You get a warning in the last 20 meters. Crossing the boundary immediately fails the run. Death, loss of the assigned equipment or running out of time also ends it. Return to retry. Replays can earn an unpaid gold bonus once per site.

The mod limits gang waves to five active targets. With ViceHook 0.10.0 or newer, pink minimap dots follow active targets. Overhead arrows appear on visible targets within 20 meters. Only qualifying kills and game-confirmed knockouts or incapacitations with the assigned weapon count. Temporary knockdowns earn no credit. Vehicle chains may miss credit if another actor destroys a vehicle. The mod attempts to return borrowed equipment and clean up its NPCs after each attempt.

## Keyboard controls

| Key | Action |
| --- | --- |
| T | Show career stats on foot within 5 meters of an idle pickup on the same level. |
| B | Claim pending rewards or check the balance on foot within 5 meters. |
| G | Move a blocked pickup to your position on foot within 25 meters of both its current and original positions. This lasts for the current session. |

Pickup models and effects are selected automatically. H and J are unbound. If a pickup is blocked, move to accessible ground within range and press G. Avoid reloading plugins during an active run or transfer.

## Records and gold medals

Gold sites keep the standard trophy and map layout. A yellow tint is attempted only when the individual marker exposes its color. The Gold label and pickup lighting still indicate the medal. The pickup shows your fastest successful time and medal. Replays can improve both. Gold requires at least 60 seconds remaining, even with a custom timer. The 25th unique clear triggers a celebration and a Windows notification sound, subject to your sound scheme.

T shows only the kills or vehicles credited at this location, plus overall earnings and gold medals. Failed runs and replays count toward the local total. Earlier versions combined targets across all sites, so local totals start at zero on upgrade. Back up Rampages.dat before upgrading.

## Optional settings

Place Rampages.ini beside the ASI and restart the game after editing. Missing or invalid values use defaults. Records and medals are shared across settings. Changes to rewards apply to future first clears only.

| Gameplay setting | Range |
| --- | --- |
| Seconds | 30 to 900 |
| Vehicles, Rifle, SMG, Shotgun, Handgun, Sniper | 1 to 100 each |
| RewardStep | 1 to 30,000 per completion number |
| FinalBonus | 0 to 250,000 |

Under [Pickup], Model selects the crate (0), skull (1) or alternate skull (2). Effect selects the crystal shell (0), light spiral (1) or plain pickup (2). Unavailable models and effects may fall back automatically.

## Police heat

Stay by the pickup during the brief pre-run check. On success, the mod only attempts to remove newly observed search records. Existing records and active pursuits are protected. If you start wanted, additional stars may remain. The game does not identify which crime created a record, so unrelated events during a run can be indistinguishable. Failed runs leave heat alone.

## Rewards and saves

Each site awards $40,000 once for a qualifying gold run, including replays. A first clear can earn both awards together. Older gold medals remain visible. Replay those sites with at least 60 seconds left to earn their new bonuses. The last of the 25 bonuses triggers the all-gold fanfare. Back up Rampages.dat before updating. V75 uses the same RP5 save format as V65. Versions before V65 cannot read RP5.

By default, each new clear pays $3,000 times your total number of first clears. The 25th adds a $25,000 bonus. The pending balance lives in Rampages.dat and does not appear as a pending entry in the phone app.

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

<img width="3440" height="1440" alt="vodka_QcOEmTvjYi" src="https://github.com/user-attachments/assets/6888c663-36e3-47c7-aaeb-e4f2425d4129" />
<img width="3440" height="1440" alt="vodka_aBD6BzCAwY" src="https://github.com/user-attachments/assets/07915227-62ba-4cca-b780-26b84063cfc1" />
<img width="3440" height="1440" alt="vodka_kopnTlcMl7" src="https://github.com/user-attachments/assets/87944a4c-bc1b-4171-9799-2c52a89f1746" />
<img width="988" height="380" alt="vodka_Ogkm6k60ZF" src="https://github.com/user-attachments/assets/20881e64-e372-4334-8dc8-37b48cd22cef" />
<img width="1398" height="977" alt="vodka_o3Kufj9Wvd" src="https://github.com/user-attachments/assets/db112650-4e00-407b-9877-8a709a61dd8b" />
<img width="1140" height="863" alt="vodka_w9q4CpnFrv" src="https://github.com/user-attachments/assets/29f45bf0-485e-4f33-b750-607a789cc9c3" />
<img width="1299" height="610" alt="CapCut_9zwW1heZM0" src="https://github.com/user-attachments/assets/570c3813-7633-42bf-9be0-201afecb93dd" />
<img width="1299" height="610" alt="CapCut_4pCOjQH5Dm" src="https://github.com/user-attachments/assets/ca8f4c9b-f15e-40a9-ac7f-39947b6f9f35" />
<img width="1299" height="610" alt="CapCut_2xgXLnu6gt" src="https://github.com/user-attachments/assets/4273c0bb-d691-400d-98d6-14a0ecdf8a57" />
<img width="1299" height="610" alt="CapCut_9po93im3Qz" src="https://github.com/user-attachments/assets/ba798b4b-e930-4d3e-80fe-b9649eda44c1" />
<img width="1884" height="1108" alt="image" src="https://github.com/user-attachments/assets/eb71367d-bec5-4171-bcf8-5141fa6cb2c7" />



portwatch-verify-adfh4gnyg2bq


