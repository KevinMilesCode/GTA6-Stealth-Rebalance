# Stealth Rebalance

**GTA VI story mode** · Linux x86-64 · PengVIn ABI 1.10 · Game build 1.0.2.1

One suppressed pistol shot can turn a guard’s head at **14 m**. Three quick shots can bring guards from **42 m** away. They search where you fired, so moving after a shot matters. A falling body or a missed check-in can still give you away.

**[Download Stealth Rebalance 1.2.1](https://github.com/KevinMilesCode/GTA6-Stealth-Rebalance/releases)** · [Install](#install) · [Settings](#settings) · [Full guide](short-echo/README.md)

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

The prebuilt ZIP needs **glibc 2.43 or newer**. If your system has an older version, [build locally](#build-locally). No trainer is required.

1. Close the game and launcher. Move any previous `short-echo` folder outside the mods directory as a backup.
2. In [Releases](https://github.com/KevinMilesCode/GTA6-Stealth-Rebalance/releases), download **`Stealth-Rebalance-1.2.1.zip`** under **Assets**. GitHub’s *Source code* archives require a separate build.
3. Extract the ZIP into `~/.local/share/PengVIn/mods/`. Check that `short-echo/mod.toml` and `short-echo/libshort_echo.so` sit together.
4. Open **PengVIn → Mods**, enable **Stealth Rebalance** and start story mode.

**Upgrading?** This replaces **Suppressor Alerts & Guard Check-Ins** in the same folder. Version 1.1’s saved **Hide enemy glow in Focus** switch carries over as **Hidden** (on) or **Original** (off). Choose **Visible only** to try the new mode.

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
- **Suppressed damage.** Your suppressed weapon deals 20% less base damage by default. You can disable the penalty. Normal damage falloff still applies.

## Settings

Open **Pause → Settings → PengVIn → Mods → Stealth Rebalance**.

| I want to… | Change this |
| --- | --- |
| Keep highlights only on exposed guards | **Focus highlights → Visible only** (default for new installs) |
| Keep the game’s normal Focus | **Focus highlights → Original** |
| Remove enemy glow altogether | **Focus highlights → Hidden**. Aiming can still mark visible weak points. |
| Avoid interfering with a scripted sequence | Turn **Story missions** off before starting it. Free roam stays active. |
| See who would react without sending guards to investigate | Choose **Response → Preview**. Focus and damage have separate controls. |
| Try check-ins with a nearby gang | Enable **Radio test**, wait for **On duty**, then take down one member. Switch it off afterward. |

[Guard schedules](short-echo/README.md#guard-check-ins) · [Radio test](short-echo/README.md#radio-test) · [Reaction settings](short-echo/README.md#comparing-responses) · [Performance log](short-echo/README.md#performance-log)

## Troubleshooting

<details>
<summary>Installation, missing reactions and removal</summary>

- **Missing from the Mods tab?** Check for a nested `short-echo/short-echo/` folder or a missing `libshort_echo.so`.
- **No change in game?** Check both the launcher switch and the in-game **Enabled** setting. Confirm your game build and look for the startup line in `~/.local/share/PengVIn/mods/.pengvin/logs/short-echo.log`.
- **A highlight appears late?** A narrow gap or unusual pose can hide the few body points Focus checks. Fast movement and crowds can delay updates by a few frames. Manual tags and awareness arrows are separate.
- **Guards stayed put?** Combat and scripted routines can take priority. [Diagnostics](short-echo/README.md#diagnostics) explain the log. Include your game build, PengVIn version and steps to reproduce when [reporting an issue](https://github.com/KevinMilesCode/GTA6-Stealth-Rebalance/issues/new/choose).
- **Want to remove it?** Disable the mod in PengVIn and restart. To uninstall, close the game and launcher and move `short-echo` out of the mods directory.

</details>

## Build locally

With Bash and a C++17-capable GCC on Linux, run this from the repository root. The PengVIn header is included.

```sh
bash short-echo/src/build.sh test
```

This builds the library and runs the tests without launching the game. Install the resulting `short-echo` folder as above.

[Technical credits](short-echo/CREDITS.md) · [Kerosene license](short-echo/KEROSENE-LICENSE.txt) · [PengVIn SDK notice](short-echo/src/pengvin_mod.h)
