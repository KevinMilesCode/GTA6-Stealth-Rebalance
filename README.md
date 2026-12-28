# Suppressor Alerts & Guard Check-Ins

A GTA VI story mode mod for PengVIn. Guards can hear suppressed gunfire, investigate a body hitting the ground and check on a teammate who misses a radio call. They search the location of the sound or the missing guard’s last post. Move away and they can end up searching an empty spot.

**Version 1.0.0** · Linux · GTA VI build 1.0.2.1 · PengVIn ABI 1.10

## How stealth changes

| Event | Default response |
| --- | --- |
| First suppressed pistol shot | Investigate within 7 m, turn toward the shot out to 14 m |
| Second and third shots | Investigate out to 28 m, then 42 m |
| First suppressed shot from a non-pistol | Start at 42 m |
| Continued fire | Reach up to 84 m, with up to 3 minutes of quiet needed to reset |
| A body falls after a suppressed hit | Hear it within 16 m outdoors or in one room, 8 m across room boundaries |
| A guard misses a check-in | Send a teammate to the last known post. Escalate if the next call goes unanswered |

Organized crews and security teams use different schedules. Ordinary street gangs have no scheduled calls. Police dispatch stays under the game’s control.

## Build and install

From the repository root, use Bash and a C++17-capable GCC on Linux.

```sh
bash short-echo/src/build.sh test
```

This builds `short-echo/libshort_echo.so` and runs the simulated host tests. Omit `test` for a build alone. No game launch is required.

1. Close the game and launcher. Back up any previous installation.
2. Copy the built `short-echo` folder into `~/.local/share/PengVIn/mods/`. Keep that folder name so PengVIn retains your settings.
3. In the launcher’s **Mods** tab, enable **Suppressor Alerts & Guard Check-Ins**.

## Settings

Open **Pause → Settings → PengVIn → Mods → Suppressor Alerts & Guard Check-Ins**.

- **Story missions** starts on. Turn it off before a scripted stealth section to suspend the mod’s effects during missions and flagged activities. Free roam stays active.
- **Suppressor damage -20%** reduces damage from the player’s current suppressed weapon. Switch it off to keep the game’s normal damage.
- **Radio test** starts off. Turn it on for quick checks across nearby crews, including street gangs. Turn it back off for normal schedules.

[Full settings, guard schedules and diagnostics](short-echo/README.md) · [Technical credits](short-echo/CREDITS.md) · [Kerosene license](short-echo/KEROSENE-LICENSE.txt)
