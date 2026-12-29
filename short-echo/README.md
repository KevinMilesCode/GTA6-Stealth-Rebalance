# Stealth Rebalance

Version 1.2.2 for GTA VI story mode on Linux with PengVIn ABI 1.10 and game build 1.0.2.1. This updates **Suppressor Alerts & Guard Check-Ins** in place. The folder, settings and log keep the original `short-echo` ID. No trainer is needed.

Open **Pause → Settings → PengVIn → Mods → Stealth Rebalance**. **Enabled** starts on once you enable the mod in the launcher. Turn it off here to suspend the mod during play. The mod uses the game's normal controls and adds no hotkeys. It works offline, with no extra mod dependencies. It makes no direct edits to saves. The game can still save the consequences of a fight or a mission. Keep a manual save before experimenting.

**Focus highlights** has three settings. They affect scanning and aiming. Slow motion, the ability meter and highlighted objects stay under the game's control.

| Setting | What you see |
| --- | --- |
| **Visible only** (default) | An exposed guard can glow from head to toe, even when only partly visible. Aiming keeps the game's weak points. Solid cover that completely conceals the guard blocks both effects. |
| **Original** | The game's usual Focus effects, including silhouettes through cover. |
| **Hidden** | Removes enemy glow, even in the open. Aiming can still show weak points on visible body parts. |

If PengVIn already saved **Hide enemy glow in Focus** in version 1.1, the upgrade keeps that preference. On becomes **Hidden** and off becomes **Original**. Choose **Visible only** to try the new behavior. Other settings carry over.

**Story missions** starts on. Turn it off before a scripted stealth section to pause the Focus filter, added shot reactions, fall noises, check-ins and damage penalty during missions. Some activities share the game's mission flag and follow the same setting. Free roam remains active. The mod drops pending checks and restores the player's weapon multiplier when you opt out. A guard already alerted can stay alert, so use a checkpoint if necessary. Loading screens, cutscenes and character switches suspend new orders.

**Suppressor damage -20%** is also live. Leave it on to reduce the damage of the suppressed gun in your hands. No restart is needed to change these switches.

## What guards hear

A guard can investigate where a sound occurred. Moving away can draw attention to an empty spot. The mod never gives an NPC the player's identity as a combat target. The game can still spot you or react to impacts.

| Suppressed fire nearby | Hearing distance | Quiet time to reset |
| --- | ---: | ---: |
| First pistol shot | 14 m | 30 s |
| Second | 28 m | 60 s |
| Third, or first rifle, SMG, shotgun or other non-pistol shot | 42 m | 90 s |
| Next | 56 m | 120 s |
| Next | 70 m | 150 s |
| Further shots | 84 m | 180 s |

The first pistol shot draws a search within 7 m and a turn farther out. Repeats draw searches, with more distant guards drawn in at high alert. The quiet time is how long another shot will escalate the response. Guards choose how long to stay at a search. Each shot starts the quiet period again. Changing guns keeps the current level. Firing over 100 m from the last shot starts a new sequence. Moving after firing does not redirect an existing search.

**Body fall (m)** defaults to 16 outdoors and within one room, even behind a guard. Different known rooms, separate interiors and indoor–outdoor boundaries halve it to 8 m. Missing room information leaves the full range. The game supplies room IDs, so an open door can still count as a boundary. Zero disables these reactions.

A fresh suppressed hit needs evidence of a collapse. The mod waits for ground contact or a measured drop and stop. A wounded victim who falls fully before starting to crawl can also make noise. A recent hit alone is insufficient. A guard can turn, then investigate, or redirect a muzzle search to a separate landing. A 4.5 s cooldown normally prevents repeat searches.

## Guard check-ins

**Guard check-ins** starts on. The game still handles calls for backup and police dispatch. The mod watches for at least two eligible members of the same local team on foot. They share a schedule that runs even if you never fire a shot. A teammate who goes down in melee can miss a check-in too.

| Crew | Normal interval | Retry after one missed reply |
| --- | --- | --- |
| Street gangs, ordinary dealer and bank guard models | No scheduled calls | None |
| Organized operations, including selected compound crews, cartel and mafia | 5–8 minutes | 50–80 seconds |
| Private and warehouse security | 4–6 minutes | 40–60 seconds |
| Estate and penthouse security | 3–5 minutes | 30–50 seconds |
| Elite and tactical guards | 2–3 minutes | 20–30 seconds |

These intervals use the gameplay timer. The first call can happen anywhere in the first interval to simulate arriving during a shift. A takedown leaves the clock running. When a teammate reacts to a suppressed shot or a nearby fall, the next call comes within a third of a normal interval. An earlier deadline stays in place.

- **One missed reply** makes the crew suspicious. The closest available teammate checks the missing guard's last standing position. If the guard recovers before the retry, the crew can stand down.
- **Two missing teammates at one call or a second missed reply** puts the crew on high alert. All eligible teammates receive a request to investigate the last known post of one missing guard.
- **A teammate spots a body** and the crew goes on high alert immediately, searching where the body was seen. A witness must be within 12 m, facing the fallen person, with a clear view. The check runs about once per second.
- **High alert** lasts 90 seconds. While on high alert or waiting for a missed reply, a crew member who would normally turn toward a suppressed shot instead investigates it in Escalate mode. These are simulated changes in attention. The game still handles identification and combat. Check-ins add no radio audio.

To see the schedule, open **Pause → Settings → PengVIn → Mods → Stealth Rebalance**, enable **Guard check-ins** and choose **Response → Preview**. Approach a group in free roam. **On duty** shows the crew type and time until its next check. **Missed reply** shows the retry time. In Preview no tasks are issued. Switch to **Escalate** to enable responses. A mode change resets the schedule.

## Radio test

Open **Pause → Settings → PengVIn → Mods → Stealth Rebalance** and turn **Radio test** on. With the default **Guard check-ins** and **Escalate** settings, that's the only switch you need. It starts off and PengVIn saves your choice.

1. Approach two or more gang members or guards on foot in free roam. **On duty** confirms the mod has seen them standing. The test treats up to 12 recognized NPCs within 60 m of you as one crew, even street gangs, dealers and bank guards. Unrelated groups can get mixed together. If the mod needs more people, try aiming toward the group so it can check the area around your target too.
2. Take one down. The test checks roughly once per second. If the mod is tracking a fresh collapse, the first test call can wait one scan to give nearby NPCs a chance to hear the landing. **Body fall** shows the number of requests from that sound. Knockouts require two seconds down to miss a call and other sustained falls require five. **Missed reply** shows how many requests went to the nearest available teammate. A teammate already investigating the fall may still be busy.
3. If the person stays down, **High alert** follows about five seconds after the missed reply. A visible body or two people down together can trigger it directly. For a clean radio test at the defaults, keep the second NPC more than 16 m from the first and both more than 28 m from you. The mod adds text notifications without voice audio.

Turn **Radio test** off to clear the test crew and restore the normal schedules. The switch leaves shot and fall ranges alone. **Preview** shows predictions, **Turn only** limits responses to turns, and **Observe base AI** or disabling **Guard check-ins** suspends the test. With **Gang site NPCs** enabled, the test also considers recognized gang and guard models in population types 6–8. Player allies, police and identified story characters stay excluded.

## Suppressor damage

The mod uses the game's multiplier for the current weapon on the controlled character. It requests 0.8 while the gun is suppressed, then restores 1.0 on a swap, removal or opt-out. NPC weapons keep their own settings. The game's built-in falloff still applies. Armor, hit location, critical hits, wounded states and rounding affect the actual health loss. Avoid combining this with another mod that writes the same per-weapon multiplier.

This uses no changes to health or game archives. The weapon adjustment also applies in **Preview** and **Observe base AI**. Turn it off for a stock comparison.

## Comparing responses

**Gang site NPCs** starts on and includes guards at compounds and other gang locations. Turn it off to restrict reactions to street populations. **First pistol shot (m)** and **Second shot (m)** set the first two radii. Each further shot adds the first radius up to the sixth level, with a maximum of 100 m for custom values.

**Response** defaults to **Escalate**, which applies the reactions. **Turn only** limits them to turns. **Preview** shows predicted orders and leaves NPCs alone. **Observe base AI** watches nearby NPCs without assigning tasks or check-ins. For an unmodified comparison, turn off **Suppressor damage -20%** and choose **Original** for **Focus highlights**.

At Kingpin Bowling, use **Visible only** to scan a guard through the counter opening. Move until the wall beside the doorway completely hides the guard, then peek back. Check that the glow disappears and comes back. Repeat while aiming. Compare with **Original** and **Hidden** from the same spots. At the docks, compare the guard and the highlighted truck. Only the guard’s glow should change.

1. Test the first pistol shot with two idle gang members about 10 and 20 m away. Fire away from them and move out of sight. The second shot can reach both of them.
2. For a fall test turn **Guard check-ins** off. Wait out the quiet period. Use one suppressed pistol shot with an unaware witness 12–15 m from the victim and both over 28 m from you.
3. For a radio-only comparison set **Body fall (m)** to zero, enable **Guard check-ins** and **Radio test**, then wait for **On duty**. Restore the fall setting and switch off **Radio test** afterward.

## Limits

- **Visible only** checks lines from the rendered camera to a few points on each character that Focus wants to highlight. A clear view of one sampled body part is enough. A narrow gap, a crouched pose or an unusual collision shape can hide the glow even when you see a sliver of the guard. Fast movement and crowded scenes can delay changes by a few frames. The filter also applies to non-hostiles that use the same effect. Awareness arrows and manually placed tags are separate. If PengVIn cannot validate the expected Focus call, the mod logs a warning and keeps the original highlights.

- The mod recognizes models and affiliations. **Gang site NPCs** includes compound populations such as Kingpin Bowling and Brooks Boatworks. Separate known role lists select check-in crews. A generic private guard at a bank can still qualify. Named story characters, cops, the partner, allies and busy combatants are excluded from new orders.
- The game chooses which nearby NPCs it returns, whether they can walk to a sound and whether they will finish a task. Scripted routines and combat can take priority. Sound uses straight-line distance. Only body falls use room boundaries.
- Each search considers at most 96 nearby entries and requests at most eight reactions. Up to 16 possible victims are tracked. The last-shot timer fills in missed shooting frames. Very fast fire can still merge between samples. The mod asks about the gun in hand and can fall back to the active character's locker if the query fails.
- Guard discovery is spread across frames. A guard must have been seen standing to miss a check-in. Changing character, entering or leaving a flagged scene, or turning a feature off can clear its pending work. Turning a feature off cannot undo tasks that the game has accepted.

## Install and remove

In **Mods → Browse → Sources**, add the [official GitHub repository](https://github.com/KevinMilesCode/GTA6-Stealth-Rebalance) as a source. Choose **Install** in **Browse** and enable **Stealth Rebalance** under **Installed**. Close the game before using **Update**, disabling the mod or choosing **Remove**.

For a manual install, close PengVIn too. Back up the old `short-echo` folder outside the mods directory, then extract the package into your configured mods directory (normally `~/.local/share/PengVIn/mods/`). Confirm `short-echo/mod.toml` and `short-echo/libshort_echo.so` are together. Enable the mod under **Installed**. To roll back, move the new folder out and restore the backup with its original name. Restart after changing files.

## Diagnostics

**Preview** shows brief messages and writes a log. **Log shots** is on by default and records live requests and guard check-ins. **Radio test** shows status notifications even with logging off. Look in `~/.local/share/PengVIn/mods/.pengvin/logs/short-echo.log`. A turn or search count reports the requests made or predicted, never proof that the game completed them.

- `FallV1` includes the shot time, whether the target was seen standing, the available evidence and the outcome. Look for `status=landed`, then `HearV2` with `sound=fall`. The `muffled` count covers NPCs outside the reduced range. `Requests fall` includes the interior, room key, number across a boundary and reduced radius. A zero request count can mean the only nearby NPC is busy.
- `RadioV1` records test recruitment on entry, when readiness changes and occasionally while waiting for a crew. Counts cover newly evaluated candidates. Cached and existing members can be skipped. `Check-in | Radio test` records the stages. `ResponseV1` marks sampled radio requests with `radio` to distinguish them from reactions to shots or falls.

- `HearV2` shows the sound origin, nearby list sources, number of slots, viable candidates, closest candidate distance, additional matches, outstanding fall watches and exclusion counts. `focus` and `sample` use model ID, population type and filter result. A population of 4294967295 means unread. An absent candidate gives a nearest distance of −1. The slot count can include the player, duplicate references and empty entries.
- `Requests` counts issued tasks. `ResponseV1` samples up to four recipients with logging enabled. It compares distance and direction toward the sound after about 0.95 seconds for a turn or 1.9 seconds for a search. A smaller angle means facing closer to the sound. An angle of −1 means unavailable. A new request to the same NPC replaces an outstanding sample. These observations cannot prove why someone moved.
- `plain` means the weapon was found without a recognized fitted suppressor.
- `mixed copies` means matching guns disagree about suppression.
- `eligible=0` means none of the scanned NPCs passed the filters.
- `eligible` counts idle listeners within range and off cooldown. A request can still be refused.

For hit comparisons, leave **Body fall (m)** above zero and **Log shots** on. `DamageV1` samples the aimed NPC before the shot and about 250 ms later. Use matching ammo, armor, model, hit location and distance. A hit flag can be stale. Discard fatal hits and bursts when estimating a damage ratio.

The [source repository](https://github.com/KevinMilesCode/GTA6-Stealth-Rebalance) includes C++ tests. Run `bash short-echo/src/build.sh test` from its root with GCC on Linux to exercise the library in a simulated host.

## Performance log

**Performance log** defaults to on. It works independently of shot diagnostics. PengVIn appends `PerfV1` records to `~/.local/share/PengVIn/mods/.pengvin/logs/short-echo.log`. No separate recorder is required. Look for the latest mod startup line, then periodic records about every 10 seconds during play. A normal host shutdown writes a final partial window if needed and a session summary. A forced quit or crash can leave only the periodic records. Switching off the mod or its logging closes the current timing session and writes the totals. Turning it back on starts a new session.

- The mod records script tick work in microseconds. The time includes camera checks on ticks counted by `focus_ticks`. The separate rendering callback is outside this timer. `avg_us`, `p95_le_us`, `peak_us` and `over_1ms` give the mean, a histogram upper bound for the 95th percentile, the maximum and the number of callbacks taking over 1 ms. The timing excludes the summary writer. `peak_frame` and `peak_work` identify the slowest callback. Work labels can overlap.
- `calls` counts game-native invocations and `peak_calls` gives the largest count in one callback. They measure work volume. Individual calls can cost different amounts of time.
- `host_avg_ms`, `host_max_ms` and `host_over_33ms` summarize PengVIn script tick intervals in milliseconds. Gaps over 250 ms are counted separately. Mods running on the same script tick see the same host interval. They include work outside these mods and cannot measure rendered FPS or identify the cause of a hitch.
- A session line includes the earlier windows. Avoid adding these values together twice. UTC Unix timestamps and frame numbers help align the logs.


## Terms

© 2026 KevinMilesCode. Personal play is permitted. Please share the official link and request permission before redistributing or selling copies. See [LICENSE](LICENSE), [credits](CREDITS.md) and the [Kerosene notice](KEROSENE-LICENSE.txt).
