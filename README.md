# Stealth Rebalance

**Story mode** · Build 1.0.2.1 · PengVIn ABI 1.10 · Linux x86-64

A guard who never hears your shot can still hear a teammate hit the ground. Even a quiet takedown can lead to a search when that teammate misses a check-in. Meanwhile, Focus only highlights enemies you can see.

**[Build locally](#build-locally)** · [Install](#install) · [Releases](https://github.com/KevinMilesCode/GTA6-Stealth-Rebalance/releases) · [Suppressors](#suppressors-and-guard-reactions) · [Guard check-ins](#guard-check-ins) · [Settings](#settings) · [Full guide](short-echo/README.md)

## Focus highlights

| Scanning at Brooks Boatworks | Aiming at Kingpin Bowling |
| --- | --- |
| [![Focus highlights three exposed guards, a yellow truck and a red canister at the docks](docs/images/dock-scan.png)](docs/images/dock-scan.png) | [![A guard visible above a counter keeps the full Focus glow and aiming weak points](docs/images/counter.png)](docs/images/counter.png) |

**Visible only** keeps the normal Focus glow and weak points when a guard peeks over cover. Move behind a solid wall and the glow disappears. Slow motion and object highlights stay intact.

<details>
<summary>See a guard walk behind a wall during one scan</summary>

Follow the guard in the bright doorway from right to left. The guard beside the counter stays visible throughout. Open any frame for the full-size view.

| In the doorway | Behind the wall | Back in view |
| --- | --- | --- |
| [![The walking guard glows red in the doorway](docs/images/walk-door.png)](docs/images/walk-door.png) | [![The wall left of the doorway conceals the walking guard](docs/images/walk-wall.png)](docs/images/walk-wall.png) | [![The walking guard glows again in the opening to the left](docs/images/walk-back.png)](docs/images/walk-back.png) |

</details>

## Suppressors and guard reactions

One suppressed pistol shot can turn a guard’s head from **14 m** away. Within **7 m**, they can come looking. Fire again and guards farther away can join the search. They head for the spot where you fired, so moving afterward matters.

| Suppressed fire | Hearing range | Quiet time to reset |
| --- | ---: | ---: |
| First pistol shot | 14 m | 30 seconds |
| Second pistol shot | 28 m | 1 minute |
| Third pistol shot or first shot from any other weapon | 42 m | 90 seconds |
| Continued fire | 56 → 70 → 84 m | 2 → 2½ → 3 minutes |

Each shot restarts the quiet period. Switching guns keeps the current level. Firing more than 100 m from your last shot starts a new sequence.

**Damage.** Your suppressed gun deals 20% less damage by default. Turn off **Suppressor damage -20%** to restore normal damage. The game’s usual damage falloff still applies.

**Hearing a fall.** After a suppressed hit, guards can hear someone collapse even with their backs turned. The default range is **16 m** outdoors or in the same room and **8 m** across known room boundaries or between indoors and outdoors. A guard can leave the firing spot to investigate where the body landed.

## Guard check-ins

With **Guard check-ins** on by default, organized crews can notice a missing teammate even after a quiet **melee takedown**. The mod needs to see at least two eligible teammates on foot before one goes down.

- **One missed reply** sends the nearest available teammate to check the missing guard’s last post. If the guard recovers before the retry, the crew can stand down.
- **A second miss or two people missing at once** puts the crew on high alert. All available teammates can join the search at the last post.
- **Spotting a body** triggers high alert immediately, even if nobody heard the fall. If a teammate faces the body and has a clear view within **12 m**, the crew searches where the body was seen.

**High alert lasts 90 seconds.** During that time or while waiting for a reply, a guard who would usually just turn toward a shot can investigate it instead. The game still handles identification, combat and police dispatch. Check-ins add no radio audio.

| Crew | Normal check-in interval | Retry after a miss |
| --- | ---: | ---: |
| Street gangs, ordinary dealers and standard bank guards | No scheduled calls | — |
| Organized crews, including cartel and mafia | 5–8 minutes | 50–80 seconds |
| Private and warehouse security | 4–6 minutes | 40–60 seconds |
| Estate and penthouse security | 3–5 minutes | 30–50 seconds |
| Elite and tactical guards | 2–3 minutes | 20–30 seconds |

You can arrive partway through a shift, so the first call may come sooner. Taking down a guard leaves the clock running. If a teammate reacts to a suppressed shot or a fall, the next check comes within a third of the usual interval.

## Install

**The 1.2.2 download is still a draft.** You can [build the source](#build-locally) now. The launcher and archive steps below apply once the release is public.

You’ll need PengVIn with ABI 1.10 and Linux x86-64 with glibc 2.38 or newer for the prebuilt download. No trainer, additional mods or custom hotkeys are required.

### In PengVIn

1. Close the game. In **Mods → Browse → Sources**, paste this into **Source link**.

   ```text
   https://github.com/KevinMilesCode/GTA6-Stealth-Rebalance
   ```

2. Choose **Add**, find **Stealth Rebalance** in **Browse** and select **Install**.
3. Open **Mods → Installed**, enable **Stealth Rebalance** and start story mode.

### Manual install

Close the game and launcher. Download **`short-echo-1.2.2-linux-x86_64.tar.gz`** from [Releases](https://github.com/KevinMilesCode/GTA6-Stealth-Rebalance/releases). Extract it into your configured mods directory, usually `~/.local/share/PengVIn/mods/`. Check that `mod.toml` and `libshort_echo.so` sit directly inside `short-echo/`. Enable the mod under **Installed**.

### Upgrading

Close the game and choose **Update** under **Mods → Installed**. For a manual install, move the old `short-echo` folder outside the mods directory as a backup before extracting the new one. Do this before switching from a manual install to Browse, too.

PengVIn keeps your saved settings. To limit enemy highlights to guards you can see, choose **Focus highlights → Visible only**.

## Settings

Open **Pause → Settings → PengVIn → Mods → Stealth Rebalance**. Changes apply during play. **Enabled** pauses or resumes the mod. **Story missions** starts on. Turn it off before a scripted section to keep the mod active only in free roam.

| Focus highlights | What you see |
| --- | --- |
| **Visible only** (default for new installs) | Partly exposed guards keep the usual glow and aiming weak points. Solid cover hides both. |
| **Original** | The game’s normal Focus, including silhouettes through cover. |
| **Hidden** | No enemy glow. Aiming can still mark visible weak points. |

| Response | What guards do |
| --- | --- |
| **Escalate** (default) | Turn or investigate depending on the sound and the crew’s alert level. |
| **Turn only** | Turn toward the disturbance without an added search. |
| **Preview** | Continue their usual routines while you see which reactions the mod would request. |
| **Observe base AI** | Follow the game’s own behavior while the mod records nearby reactions. Check-ins pause. |

**Try check-ins with a street gang.** Leave **Guard check-ins** on and **Response** set to **Escalate**. Switch on **Radio test**, approach a group on foot and wait for **On duty**. Take one member down out of sight. Look for **Missed reply**, then **High alert** about five seconds later if they stay down. Turn **Radio test** off to restore normal schedules.

- **Hearing.** Adjust **First pistol shot (m)**, **Second shot (m)** and **Body fall (m)**. Setting the fall range to zero silences the landing. A teammate can still see the body.
- **Who reacts.** **Gang site NPCs** includes posted guards and compound crews by default. Turn it off to limit reactions to street populations.
- **Diagnostics.** **Log shots** records shots, check-ins and reactions. **Performance log** records timing summaries. Both start on, stay local and can be switched off independently.

Keep a manual save before a scripted stealth section. The mod works offline and makes no direct save edits. The game can still save the consequences of a fight. Avoid using two mods that change the same Focus effects or weapon damage multiplier.

[Guard schedules](short-echo/README.md#guard-check-ins) · [Radio test](short-echo/README.md#radio-test) · [Reaction settings](short-echo/README.md#comparing-responses) · [Performance log](short-echo/README.md#performance-log)

## Troubleshooting

<details>
<summary>Installation, missing reactions and removal</summary>

- **Missing from the Mods tab?** Check for a nested `short-echo/short-echo/` folder or a missing `libshort_echo.so`.
- **No change in game?** Check both the launcher switch and the in-game **Enabled** setting. Confirm your game build and look for the startup line in `~/.local/share/PengVIn/mods/.pengvin/logs/short-echo.log`.
- **A highlight appears late?** A narrow gap or unusual pose can hide the few body points Focus checks. Fast movement and crowds can delay updates by a few frames. Manual tags and awareness arrows are separate.
- **Guards stayed put?** Combat and scripted routines can take priority. [Diagnostics](short-echo/README.md#diagnostics) explain the log. Include your game build, PengVIn version and steps to reproduce when [reporting an issue](https://github.com/KevinMilesCode/GTA6-Stealth-Rebalance/issues/new/choose).
- **Want to remove it?** Close the game. Disable the mod under **Installed**, then choose **Remove**. For a manual install, close PengVIn and move `short-echo` out of the mods directory. To roll back, restore your backup with the original folder name.

</details>

## Build locally

With Bash and a C++17-capable GCC on Linux, run this from the repository root. The PengVIn header is included.

```sh
bash short-echo/src/build.sh test
```

This builds the library and runs the tests without launching the game. Install the resulting `short-echo` folder as above.

## Terms of use

© 2026 KevinMilesCode. Download, build and play for personal use. Please share the official link. Get permission before redistributing the mod or its source, publishing modified versions or selling copies.

[Full terms](LICENSE) · [Technical credits](short-echo/CREDITS.md) · [Kerosene license](short-echo/KEROSENE-LICENSE.txt) · [PengVIn SDK notice](short-echo/src/pengvin_mod.h)
