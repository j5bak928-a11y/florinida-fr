# Florinida FR 1.0.0

**This guide describes 1.0.0.** Check the version next to the download links. Older versions have different controls. Some workflows still need in-game confirmation. See [known issues](RELEASE-NOTES.md#known-issues-and-open-checks).

![Florinida FR white Key Lento Police SUV on a coastal causeway](https://raw.githubusercontent.com/ItsMK1/florinida-fr/cdfb4a3d1e08cb885b78b76312fa372124e2bbd7/assets/branding/florinida-fr-banner.png)

Patrol Leonida in GTA VI single-player for any of 17 police, sheriff and highway patrol departments. Take dispatch calls, stop drivers, call backup, transport prisoners and follow your cases through the court docket.

FFR adapts [CopHolster 0.7.8](https://github.com/dutchxarms/GTA6-Copholster) and K9 Patrol 0.8.20 with permission from **DutchxArms** and uses [VIbrant 0.15.5](https://github.com/properrrr/VIbrant) by **Proper** for emergency lighting. [Full credits](CREDITS.md)

**LARP + LARP Frontier + VODKA** · [Release notes and known issues](RELEASE-NOTES.md) · [Public releases](https://github.com/ItsMK1/florinida-fr/releases)

[First shift](#your-first-shift) · [Controls](#controls) · [Dispatch](#dispatch) · [Traffic stops](#traffic-stops) · [Evidence](#searches-and-evidence) · [Custody](#custody-and-booking) · [MDT](#mobile-data-terminal) · [Support](#troubleshooting)

## Install or update

**[Windows Setup 1.0.0](https://github.com/ItsMK1/florinida-fr/releases/download/v1.0.0/FlorinidaFR-Setup-1.0.0.exe)** · [Full ZIP](https://github.com/ItsMK1/florinida-fr/releases/download/v1.0.0/Florinida-FR-1.0.0.zip)

Use Windows x64 with Scarlett **1.0.2.1**. Both downloads include VIbrant FR and the integrated holster controls. Disable standalone CopHolster, VIbrant and Lightbar to avoid duplicate controls. Frontier still needs in-game verification.

1. Close the game and launcher. Move any old `TKFR.dll` out of the active mods folders.
2. Run Setup. Choose your launcher folder and confirm the launcher name shown. Use **Browse** if it isn't listed.
3. Select **Install** or **Update**. Setup keeps your settings, stations, MDT records and working ViceHook. Confirm **Repair** only if Setup reports a ViceMenu conflict.
4. Launch your usual profile, load free roam, put the phone away and press **T**. The mod starts off duty.

| Launcher | Folder to select | Fresh ViceHook without ViceMenu | Before starting |
| --- | --- | --- | --- |
| LARP | Folder containing `series-x.cmd` or `series-s.cmd` | 0.15.0 | Use your usual profile. |
| LARP Frontier | Active installation with `launcher.cmd` and the `bin` folder | 0.15.0 | Select the game installation if you have several tracks. |
| VODKA | Folder containing `vodka.exe` | 0.15.0 | Enable native mods. Check the extra mods folder for an older copy of the plugin. |

**Upgrading from 0.6.0?** Setup preserves your existing ViceHook. If F2 patterns are unavailable, check for an older runtime. VIbrant FR needs a VISE host. Use one compatible [ViceHook](https://github.com/0x000NULL/vicehook/releases/tag/v0.15.0) installation and check compatibility with your other mods before changing it.

With official ViceMenu 0.9.0 or 0.9.1 in the selected mods folder, Setup downloads [ViceHook 0.9.1](https://github.com/0x000NULL/vicehook/releases/tag/v0.9.1) if the DLL is missing. If Setup recognizes a conflicting 0.3.2 or 0.3.3 DLL from Florinida FR, choose **Repair** to save the old DLL as `mods/ViceHook.dll.<id>.bak` and install 0.9.1. **Cancel** leaves the files alone.

Run Setup once per installation. Each folder keeps its own records and controls. A player on VODKA 0.7.3 confirmed radio access, duty and an active Stabbing call after manually reinstalling ViceHook. Series S gameplay still needs verification.

**Frontier input.** Setup adds `LARP_TRAINER=1` to that installation's `env.ini` for controller navigation if you haven't set a value. Explicit choices, including `0`, stay intact. Uninstall keeps launcher preferences. If Frontier resets the setting after an update, **T** and keyboard navigation still work without the controller connection. Run **Update** to restore the default for controllers.

## Your first shift

The first time you play, a card at the top left names one thing to try and shows the button for it: open the radio, go on duty, use the action wheel, pull over a car, walk to the window and end the stop. Each card ends when you have done it. It hides during calls. To stop it or play it again, use the last row of the duty page or of **Dispatch settings**.

### 1. Get ready at the station

Press **T** to open the radio. Use **Up/Down** to highlight a row, **Enter** to choose and **Left** to go back. On a controller, press **D-pad Down twice**, navigate with the D-pad, choose with **A** and go back with **B**.

- Choose **Police**, **Sheriff** or **Highway**, then your department. You can change it whenever you are off duty. Your officers, uniforms, cars, backup and MDC follow the choice. **Go on duty** and **Teleport to Station** are separate choices. At most departments you can start your shift anywhere. At **Hamlet**, walk to the floating clock inside the station instead: duty, armory, locker, motor pool and workshop are at their own icons there and not on the radio.
- Choose **Go on duty**, then **17B3** (Seventeen Bravo Three), **17D2** (Seventeen Delta Two) or **17S1** (Seventeen Sierra One). Dispatch confirms the unit and the radio switches to **Available**. Your callsign appears at the top of the radio until you go off duty.
- Choose **Set busy** if you want time to get ready without incoming calls. Dispatch uses your callsign when you accept a call, start a vehicle pursuit, confirm an arrest, clear a call or end the shift. When patrol, air support, EMS, fire or prisoner transport accepts your request, listen for your callsign and the responding service.
- Select **Teleport to Station** or travel to your department's marker. At the locker, open **T → Police services → Station services → Locker** and choose a uniform. Each station service requires you to be near its own map pin.
- For a story character, start free roam as Jason or Lucia, then choose the matching **Cop Jason** or **Cop Lucia** option at the locker. Choose **Restore story character** or go off duty to return to the original outfit. Both outfits are experimental. Hat changes can reset Lucia’s clothes. Jason’s badge or shoulder patches may render incorrectly.
- On foot at the motor pool, press **E** or open **Station services → Vehicle motor pool**. Choose one of your department's marked cars, or a motorcycle where it has a motorcycle unit. Leave the vehicle pad clear. If you went busy, choose **Set available**.

### 2. Complete a first call

Choose **T → Dispatch board → Medical assist → Accept call**. Close the radio and follow the route to Arrow Gas. Arrival registers automatically once the patient is placed and you are within 40 metres.

Approach the marked patient. Use the displayed **Call EMS** action or **T → Request assistance → EMS**. Wait for treatment and the radio update. If you cuff the patient, the medic stays with them and treats them standing or in your stopped car, so stop and give them a moment. Drive away to close the call, or choose **File call outcome → Clear scene**. Check **Shift notebook** for the report. If a scene cannot start, **Request relief and stand down** lets you continue patrol.

### 3. Stop a driver and issue a ticket

Follow a civilian in the same lane within 35 metres. Press **Numpad +** or choose **T → Traffic stop → Pull over vehicle ahead**. Leave the driver room to park. If they flee, keep visual contact after the initial pink marker disappears.

Once the vehicle is stationary, walk to the driver's window. Use the displayed license prompt or **T → Ask for ID**, then **Verify in MDT**. Back in your car, open the driver's record in the MDC, select **Issue a ticket**, pick the violation and choose **Print**. Walk to the window and choose **Serve ticket** on the wheel. Select **End traffic stop** to dismiss a compliant driver.

### 4. Book a suspect or request pickup

For a suspect you intend to arrest, use the person prompts or **Numpad 1** to freeze and **Numpad 2** to cuff. Stand close behind them and wait for **Handcuffs confirmed**. Use **Numpad 3** to escort them to a free passenger door and **Numpad 4** to seat them.

Drive to **Jail intake**. Open **T → Police services → Custody and transport → Book at jail intake**. Choose the charges, read how strong each case is and confirm. For a roadside transfer, choose **Request prisoner pickup** instead and wait for **Prisoner aboard**. If another suspect remains, return to the call before filing its outcome.

With patrol backup on scene, the last three rows of **Custody and transport** give the nearest officer an order: **cuff** the person you froze, **search** them, or **take to jail** in the patrol car the officer came in. The prisoner stays yours until they are in that car. An officer who came on a motorcycle cannot take a prisoner.

A dimmed row in the radio cannot work yet. Highlight it to read why. If it needs a station point, selecting it marks that point on your map, unless a call or your own waypoint is already there.

### 5. End your shift

Choose **Go off duty**. The notebook records your time on duty, cleared calls, completed traffic pursuits, ID checks and jail intakes. Your last eight reports remain available until your next shift. MDT cases persist across sessions.

### Ride with a partner

On duty beside your station, choose **T → Police services → Request assistance → Ride with partner**. An officer of your department follows you on foot, rides in the front passenger seat, so prisoners go in the back. A suspect with your partner right beside them does not try to break free. They keep to the passenger side and never take the driver's seat.

Orders work from up to 40 metres away:

- **One button.** Look at someone and press **Num 8** or **D-pad Right**. Your partner does what comes next: cuff, search, then walk the prisoner to your car and seat them. Looking at nobody, it is about your current suspect. With nothing left to do, it switches between follow and wait.
- **Action wheel.** Tap **K** or controller **A** once for the partner page: next step, follow, wait, cuff, get in the car, search, prisoner to the car and guard.
- **Radio.** The same orders are under **Request assistance**, with **Send partner home**.
- **Prompt.** Beside your partner, the game's own prompt offers the next step.

While they follow you, your partner runs after suspects who flee on foot and stops someone attacking you when you look at them. They hold that person for you to cuff. If a suspect shoots, they shoot back and stop when the suspect gives up.

### Switch between police and story

Off duty, the first radio page ends with **Story mode (police off)**. It switches off the radio, prompts, action wheel, map markers and every police key, and the game's own police and wanted stars are back, so you can play missions as they are. On duty, choose **Go off duty** first, which opens that page.

To bring police back, hold **T** (or click and hold both sticks on a controller) for two seconds. A message says so when you switch and each time the game starts in story mode. The mod remembers your choice.

## Controls

These are fresh-install defaults. With Num Lock on, the numeric keypad provides field shortcuts. Use **Police services → Hotkeys** to check your own bindings after an upgrade. **Default controls**, the last row there, puts every key, controller button and saved shortcut back to these defaults. Select it twice. Your other settings stay, and the settings file from before is kept beside it as `Florinida FR.ini.bak`.

A shortcut cannot use a number key, W, A, S, D, Space, Tab or one controller button alone, because the game needs those. Older shortcuts on them are ignored.

| Input | Action |
| --- | --- |
| T / D-pad Down twice | Toggle the radio. One press of D-pad Down stays the game's. |
| Hold T / click and hold both sticks for two seconds in story mode | Bring the police mod back |
| Up, Down / D-pad | Move between rows |
| Enter, Right, left-click / A or D-pad Right | Select the highlighted row. Clicking uses the highlighted row regardless of cursor position. |
| Left / B or D-pad Left | Back or close |
| Hold Alt, type a row number, release Alt | Choose a numbered radio row |
| F3 inside the radio / hold Y on a controller | Bind the highlighted row. Hold Y for one second, so a stray tap changes nothing. On the Hotkeys page a tap is enough. Press a key, or press and release one or more controller buttons. Esc or a tap of controller Y cancels. Delete clears the key; holding controller Y for one second clears the controller binding. Conflicting buttons are refused by name. |
| Y / N while the dispatch offer is displayed | Accept / decline the offer. The radio also works. |
| Hold Y / hold D-pad Down | Action wheel. Choices change on foot, on patrol, in a pursuit, at a traffic stop and with a prisoner. At jail intake, choose **Book at Jail** to open the charge form. Aim with the mouse or arrow keys (right stick or D-pad) and release to confirm. A tap or no direction does nothing; Esc (B) cancels. Movement still works while it is open. |
| F2 while driving with radio closed and emergency lights active | Cycle supported VIbrant FR patterns on the issued unit |
| Game siren button | Cycle lights only, lights with siren and off |
| E at the motor pool | Choose a patrol vehicle |
| E at Arrow Gas | Stop in the service area as the driver to repair and refuel |
| Hold End for 1.2 seconds | Request emergency assistance |
| The game's own prompt / F on foot | The next step beside you, without aiming: cuff someone you froze, escort, seat at a free car door, book at jail, photograph and collect evidence, take or store evidence at your trunk, and use station points. It also offers a first search of your prisoner, EMS for an injured person beside you and a passenger's ID. Beside a backup officer on foot it gives their next order: cuff, search or take to jail. Searching, marking a car for tow and ending a stop need the button held for most of a second, so a stray press does nothing. A ring beside the prompt fills while you hold. Strangers still need aim, and **Freeze** then shows beside them. At a traffic stop it takes you through the stop: ID, breath test and the end of the stop at the driver's window, ordering the driver out behind their door, and searching the cabin at a door or the trunk at the back. It takes a prisoner out of a car you brought them in. Beside your K9 it gives stay, follow, load and unload. |
| RMB or LT/L2 | Focus a person for context actions |
| Space / F / R at the focus prompts | Freeze or Cuff / Request ID / Talk. The game draws these prompts, so follow the key shown. |
| H | Also starts Talk with a person who can answer, unless you have bound H to something else |
| Numpad 0 | Take the displayed field action |
| Numpad 1 / 2 / 3 / 4 | Freeze or release, cuff or uncuff, toggle walking escort, seat |
| Numpad 5 / Tab in MDT | Toggle the mobile data terminal from the front seat of a police car, or on or near your motorcycle / switch desks |
| N | Tackle while running on foot or use the horn and siren controls in a vehicle |
| Z | Rest a hand on the holster while on foot in a duty outfit. Press again to relax. Use the normal draw control while ready for a quick draw. |
| Numpad + / Numpad 9 | Start or manage a stop / toggle patrol radar while driving |
| Numpad 7 | Lock the radar speed with its plate, or release it |
| Num 8 / D-pad Right, with a partner | Your partner does the next step for the person you look at. The controller button works on foot. Without a partner, both stay the game's. |
| F on foot / the game's own prompt | Mark an empty vehicle for tow when prompted |
| Period | Open coordinate and travel tools. No controller button by default. |
| T → Police services (or Traffic stop) → K9 Patrol | Command your K9 on duty. Bind any K9 row with F3 or controller Y to use it with the radio closed. In the action wheel, tap K or controller A for the next page: your partner (when you have one), K9, then Scene with cones, barriers, vehicle search, breath test and evidence. |

F7 and F8 are available for other mods. When patrolling as Jason, Florinida FR restores changes to his starting honor score and condition during the shift. You may still see a notification.

The radio, the MDT, the cards and the wheel share one look. They show controller buttons while you use a controller and keys while you use a keyboard, always with your own bindings.

## K9 Patrol

On duty, open **K9 Patrol** from Police services or a traffic stop. **Spawn K9** requests the game’s police outfit for a male Belgian Malinois. If the outfit cannot load, the dog keeps its default appearance. **Adopt focused dog** takes over a fully dressed Malinois you are looking at. Each command has its own row: recall (the dog returns to heel), stay, sit, lie down, heal K9 (restores a living dog's health), track, contain, tackle, load into or unload from your vehicle, auto ride, follow distance and dismiss. Aim at a suspect before Track, Contain, Tackle or Attack; you can keep aiming with the radio open. **Attack target (lethal)** is the only lethal command, and repeating Tackle never escalates. The page shows the dog's current state. If a command is refused, the radio shows the reason as a reply. Rows keep their names, so a saved shortcut always does the same thing. VISE isn't needed. Remove or disable the standalone K9 Patrol script, since its F9 and E listeners and double-tap attack would compete with FFR.

## Dispatch

Open **Police services → Dispatch settings** to replay the previous transmission, adjust voice volume, choose background chatter and set the frequency and types of automatic calls. Disabling a call leaves it available on the dispatch board. After a status check, open the radio to answer before backup is requested.

**Request dispatch** draws a call immediately. **Dispatch board** lets you pick one. While Available, the radio offers a call every 90 seconds by default. Set `OfferIntervalSeconds=0` in the `[Dispatch]` section of `mods/Florinida FR.ini` for manual offers only.

| Call | What to expect |
| --- | --- |
| Stolen car | The briefing names one of 16 equally likely cars. Streaming begins at 225 m and placement starts at 150 m. If the assigned spot stays occupied, dispatch searches nearby lanes with room to drive off. Once the driver is seated, FR checks for an installed alarm and lets the game run it for its normal duration. Approach within 80 m of the car to start the pursuit. |
| Hit and run | Works like Stolen car, but the driver left a crash and the car is their own. The charge is Hit and run. There is no crash scene or injured person to visit. |
| Shots fired | Streaming starts at 300 m. Placement starts at 200 m and the encounter activates at 150 m. Dispatch requests 1–5 suspects. The radio tracks the people actually placed. In tight places they stand close together. The count only drops when the game cannot place someone. The scene rechecks a fleeing suspect who dropped out of the encounter. Resolve each marked suspect. |
| Stabbing | Placement begins within 100 metres, with arrival at 40 metres. Look for one suspect and up to two civilians. Check the civilians for injuries. Only the suspect counts toward resolution. |
| Street fight | Same placement as Stabbing, but nobody is armed. Stop the attacker and check the civilians. |
| Suspicious person | One marked person who waits for you or runs. Freeze them, then talk or search. Letting them go also ends the call. |
| Store alarm | In Key Lento, offers rotate between the 24/7 interior, the Arrow Gas forecourt and the roadside outside Flip Flop House. The two exterior scenes start during the getaway on foot. One, two and three robbers are equally likely. In 90% of 24/7 calls, the game starts loading the scene at 325 m, tries to place a car and driver in one of three bays at 250 m and places the crew inside at 175 m. The crew heads for the car at 110 m, even if you’re still driving. Loading or blocked spaces can delay the getaway. The other 10% start as standoffs. A blocked getaway can also turn into a standoff. Pink suspect markers disappear after 10 seconds. The shop can still stay closed. |
| Medical assist | Meet the patient at Arrow Gas and request EMS. |

Calls appear 200 m to 1.25 km from you, anywhere on the map. In Key Lento, Stolen car, Shots fired and Stabbing each shuffle 17 locations. Elsewhere, calls use 945 street points and 177 businesses, and store alarms play out outside the shop. Most calls begin placement within 100 metres. The radio shows the distance to the scene, outstanding suspects and the outcome. If you accept a call within 100 m of its scene, dispatch moves it to another street and tells you where. When everyone is accounted for, a message says so. Drive 150 m away and the call files and closes itself, or do it on the radio. Follow the latest sighting during a pursuit. The pink marker normally lasts five seconds after flight begins. A driver who is out of sight for 30 seconds and more than 120 m away escapes. Closer than that, you have 90 seconds to find them. A driver may continue on foot or surrender.

## Traffic stops

Use **Driver and vehicle** to order occupants out, search them or inspect the cabin and trunk. Vehicle contents are simulated. Use **Talk to person**, the wheel or the Talk prompt for interviews. Choices appear in a list beside the person and replies appear as subtitles. The conversation changes with the person's role. **End traffic stop** releases a compliant driver.

With emergency lights on, starting a stop gives two short siren bursts and turns off a constant siren. Where a driver finds nowhere to pull over for about 30 seconds, such as beside a long steep bank, they stop in the lane with hazards on, away from junctions and bends. Drivers coming up behind slow down while you stand there. With **Backup on serious calls** switched on in Dispatch settings, one patrol unit also comes and parks behind the cars. Units you request yourself park there too. Still watch for traffic. If the parked car is in a bad place, choose **Find a new spot** on the Traffic stop page, or on the wheel from the driver's seat. To choose the place yourself, set a waypoint ahead of the driver and select **Use GPS pin for stop**. Both rows appear only while the stop can be moved.

Each new stop has a 30% flight chance. Retrying the same driver and vehicle within a minute preserves the previous decision. **ALPR and lidar** show patrol speed and front and rear readings. Scanning starts off. Plate checks can be sent over the radio or opened in the MDT. Set **Radar auto lock** on the Traffic stop page to a limit, and the first car above it is locked with its plate.

**Breath Test** is on the wheel's Scene page while you stand beside a stopped driver. A driver may refuse to sign a ticket, and minor violations can be a written warning instead.

## Searches and evidence

Take evidence bags at the trunk of your own patrol car. Photograph or collect what you find on people, in cars, in trunks and on the ground, then store the filled bag in your trunk. **Body camera on / off** under **Police services → Scene and evidence** shows a camera overlay on your normal view, and evidence found while it is on counts as filmed. The same page places cones and barriers, 12 at most.

## Custody and booking

An eligible standing suspect has a 20% chance to resist each cuff attempt. You get a warning first: hold **F**, or **A** on a controller, while **Keep control (hold)** shows and the arrest goes on. Let go too early or react too late and they break free, which releases the freeze. The same hold keeps a tackled suspect down. Set `ResistancePercent=0` in `[Custody]` to disable resistance.

Aim at the intended subject when several people are nearby. Freeze within 7 metres and cuff within 2.5 metres. The radio also offers **Order to freeze**, **Cuff subject**, **Search stopped subject**, **Walking escort**, **Put in car** and **Release subject**. You can detain more than one person. A living downed subject can be cuffed.

Use a free rear door on a four-seater or the front passenger door on a two-seater. Corrections pickup uses a marked Burrito and a guard. Keep the curb clear and stay nearby until the guard confirms boarding. Booking a prisoner records hearings and serves applicable warrants.

When you drive off with a prisoner, the mod marks the closest jail on your map, whichever department you work for. If a call or your own waypoint is already set, it only tells you to follow the lock icon.

## Mobile data terminal

- **On the laptop** — In a parked patrol car the camera leans in and the records show on the car's own laptop. A motorcycle and cars without a laptop use a tablet.
- **People** — **Look up driver of vehicle ahead** opens the record of the person driving in front of you. Request a photo ID and verify it against the fictional registry. A mismatch stays consistent on repeat checks. The person page shows registered vehicles, prior convictions, citations, pending charges and warrant history.
- **Plates** — Scan the vehicle ahead or type a plate. Check the model, colour, registration, tags, insurance, BOLO and owner. Verify the driver separately. A filing opened through registration includes the plate.
- **Cases** — Choose from **18 criminal charges and 39 violations**. The court weighs the evidence you collected: bagged items, photos, a witness statement and what you saw. Open a pending criminal case to request a warrant. Reopen the docket after the hearing to see the verdict. The default hearing delay is five real minutes, including time outside the game. Change `HearingDelayMinutes` under `[MDT]` for future cases.

## Assistance, fleet and lighting

**T → Request assistance** offers ground backup, air support with a spotlight, EMS, fire, hook towing, flatbed recovery and a coroner. Backup comes in your department's own cars. In a pursuit, one car chases and the others follow it. On scene, officers cuff someone you froze, search and guard them on their own, and one of them stops traffic beside a road. A car that stays stuck for about ten seconds is replaced. Units stay with you until you dismiss them or end the shift, also for your next call. If EMS cannot come, the message says why, and for someone who has died it offers the coroner. **Motorcycle backup** is available where the department has riders. **Dismiss responding units** releases patrol, air, EMS and fire. **Cancel recovery** recalls a recovery job before departure. **Radio traffic** keeps the latest 24 transmissions.

To recover a car, stand near its hood or side and mark it while stationary and empty. The trunk is reserved for searches. Request **Load onto flatbed** for the most reliable pickup. A previous installation may still bind marking to **Numpad 9** on foot. At an unlocked door, F can enter the car instead.

Station services include the motor pool, locker, armory and vehicle workshop. Supported vehicles have options for paint, livery, equipment and saved wheels. The locker offers your department's uniform for Jason and Lucia, a hat, shirt or vest where the game has one, and **Restore story character**. Key Lento's station positions and vehicle list are configurable in `mods/Florinida FR-station.ini`. Restart after editing the file. The map shows one department marker from afar and the individual service icons up close; on duty with a prisoner, the jail marker takes priority.

In a patrol vehicle, press **N** or the controller's siren button to cycle through **Code 2** (lights only), **Code 3** (lights and siren) and **Code 1** (off). On foot, **N** still tackles.

Switch on the issued unit's lights, then press **F2** to cycle through compatible VIbrant patterns or pick one in **Police services → Emergency lighting**. The first choice is **W Split**. The vehicle's live lighting layout determines which of the 15 presets are available. A vehicle that fails validation keeps its native lighting. The last two menu rows control reflected light intensity and reach.

FFR uses **VIbrantFR.asi** beside **ViceHook.dll** in the hook's mods folder. It was built for ViceHook 0.14.0's VISE host. Use a fresh game launch. Keep standalone VIbrant and Lightbar disabled to avoid competing controls. See the [lighting build notes](vibrant/README.txt).

## Travel and settings

Open **Tools** with the period key to show, copy or log XYZ, copy XYZH with heading in radians, teleport to a waypoint or enter coordinates. Use Ctrl+V to paste coordinates or **Type with D-pad**. Tools moves the occupied vehicle if you are seated. It leaves duty status unchanged.

The installer includes dispatcher and civilian voice clips and a street table. Unknown streets use landmarks. To use Windows speech for dispatch, set `PocketDispatch=0` and restart. The `[Audio]` section controls dispatch speech, dialogue, chimes and alarm volume. The public package uses a generated two-tone alarm by default. To use your own compatible recording, set `BusinessAlarmWav` or place the file beside the settings as `Florinida FR-alarm.wav`. No recording is included.

## Troubleshooting

- **`getPatterns` missing in `ViceMenu.asi`** — Close the game and run Setup again. If Repair is unavailable, check VODKA’s extra mods folder for duplicate loaders. Reinstall a matching ViceHook and ViceMenu pair or temporarily move the original `ViceMenu.asi` out of the active mods folder. The copy under `Temp` is recreated. A custom DLL stays untouched. Keep ZombieMode and its required runtime separate from ViceMenu.
- **Radio won't open** — Put the game phone away, tap its back binding and try T again in free roam. Check the latest lines in `mods/Florinida FR.log` for **Florinida FR 1.0.0** and `Input / VODKA` or `Input / LARP`. Check `mods/ViceHook.log` for runtime errors.
- **LARP trainer message on VODKA** — Check that Setup updated the folder containing the `vodka.exe` you actually run. In **Mods**, check the optional extra folder for duplicate plugins. Keep a single copy of the updated DLL and matching renderer. Restart the game.
- **Stalled call** — If all nearby lanes are occupied, leave room for dispatch to retry. You can also stand down and request another call. The 24/7 can remain locked. See [known issues and next fixes](RELEASE-NOTES.md).
- **Update or uninstall** — Use the same Setup executable. Uninstall keeps your records, settings, logs and the shared ViceHook runtime. The [developer guide](TESTING.md) covers package checks and building from source.
- **Report a problem** — In Setup choose **Create bug report**, review the preview, then **Submit to GitHub**. This opens a draft. Check it before clicking **Create**. You can also [file a report manually](https://github.com/ItsMK1/florinida-fr/issues/new?template=playtest.yml).

[Playtest guide](PLAYTEST.md) · [Contributing](CONTRIBUTING.md) · [Credits and licenses](CREDITS.md) · [GPL-3.0-only](LICENSE)
