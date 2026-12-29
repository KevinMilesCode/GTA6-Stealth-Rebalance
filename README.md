# Stealth Rebalance

**GTA VI story mode** · Build 1.0.2.1 · PengVIn ABI 1.10 · Linux x86-64

One suppressed pistol shot can turn a guard’s head at **14 m**. Three quick shots can bring guards from **42 m** away. They search where you fired, so moving after a shot matters. A falling body or a missed check-in can still give you away.

**[Download Stealth Rebalance 1.2.2](https://github.com/KevinMilesCode/GTA6-Stealth-Rebalance/releases)** · [Install](#install) · [Settings](#settings) · [Full guide](short-echo/README.md)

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

## Install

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

This replaces **Suppressor Alerts & Guard Check-Ins**. Close the game and use **Update** under **Installed**. For a manual install, move the old `short-echo` folder outside the mods directory as a backup before extracting the new one. Do this before switching from a manual install to Browse, too.

A saved **Hide enemy glow in Focus** switch from 1.1 carries over as **Hidden** (on) or **Original** (off). Select **Visible only** to try the new mode.

## Suppressors and guard reactions

| Suppressed fire | Hearing range | Quiet time to reset |
| --- | ---: | ---: |
| First pistol shot | 14 m | 30 seconds |
| Second pistol shot | 28 m | 1 minute |
| Third pistol shot or first shot from any other weapon | 42 m | 90 seconds |
| Continued fire | Up to 84 m | Up to 3 minutes |

Guards within 7 m can investigate even the first pistol shot. Every shot restarts the quiet period. Switching guns keeps the current level.

- **Body falls.** Guards can hear someone collapse after a suppressed hit, even with their backs turned. The default range is 16 m outdoors or in the same room and 8 m across known room boundaries.
- **Missed check-ins.** Organized crews can send someone to a missing guard’s last post. A second missed reply puts the crew on high alert. Street gangs skip scheduled checks. There’s no added radio audio.
- **Suppressed damage.** Your suppressed weapon gets a 20% damage penalty by default. Use **Suppressor damage -20%** to turn it off. Normal damage falloff still applies.

## Settings

Open **Pause → Settings → PengVIn → Mods → Stealth Rebalance**. Changes apply during play. **Enabled** pauses or resumes the mod. **Story missions** starts on.

Keep a manual save before a scripted stealth section. The mod works offline and makes no direct save edits. The game can still save the consequences of a fight. Avoid using two mods that change the same Focus effects or weapon damage multiplier.

| I want to… | Change this |
| --- | --- |
| Keep highlights only on exposed guards | **Focus highlights → Visible only** (default for new installs) |
| Keep the game’s normal Focus | **Focus highlights → Original** |
| Remove enemy glow altogether | **Focus highlights → Hidden**. Aiming can still mark visible weak points. |
| Avoid interfering with a scripted sequence | Turn **Story missions** off before starting it. Free roam stays active. |
| See who would react without sending guards to investigate | Choose **Response → Preview**. Return to **Escalate** for normal reactions. |
| Try check-ins with a nearby gang | Leave **Guard check-ins** on. Enable **Radio test**, wait for **On duty**, then take down one member. Switch it off afterward. |

**First pistol shot (m)**, **Second shot (m)** and **Body fall (m)** adjust hearing. Set the fall range to zero to disable it. **Gang site NPCs** includes posted guards and compound crews by default. **Log shots** and **Performance log** save local diagnostics and can be turned off independently.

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
