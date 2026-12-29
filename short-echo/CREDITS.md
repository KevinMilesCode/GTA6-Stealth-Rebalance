# Technical references

- Kerosene's [weapon data and builds](https://kerosene.gg/research/weapons/weapon-data-and-builds/) explains ammunition profiles. V1 uses the local 1.0.2.1 weapon catalog and the player's per-weapon damage multiplier.
- The local PengVIn native catalog and [VISE community project](https://git.gtahub.st/pengvin-community/pengvin-community-mods/src/branch/main/vise) helped distinguish outgoing effects from damage taken. V1 uses PED::_SET_DAMAGE_MODIFIER_FOR_WEAPON for the gun in hand. Its shot timing uses PED::TIME_SINCE_PED_LAST_SHOT alongside PED::IS_PED_SHOOTING.

- The local PengVIn Linux mod SDK supplied the ABI 1.10 header in `src/pengvin_mod.h`, including its MIT notice. The local PengVIn mod guide and Villain Wear examples document callback use, player model IDs and packed entity references.
- [ACDevkit and Kerosene contributors](https://github.com/ACDevkit/Kerosene) provided the local weapon catalog, model categories and research on inventory, nearby NPCs, mission and activity flags. See KEROSENE-LICENSE.txt. The part table in `src/catalog.h` reduces the 0.14.2 catalog to 69 weapon, base slot, attachment slot and suppressor combinations. The listener table contains the numeric keys for the Gangs and Security & Guards categories in the installed Kerosene 0.14.5 list. Kerosene credits [DurtyFree](https://github.com/DurtyFree/gta-vi-data-dumps) for ped category research.
- Kerosene's [weapon part research](https://kerosene.gg/research/weapons/parts-finishes-and-variants/) explains carried copies and fitting. Its [inventory notes](https://kerosene.gg/research/player/adding-items/) identify the character slots. If the native weapon state query fails, the fallback checks the active player model and requires consistent suppressor status across matching carried copies for hearing.
- Native identities and argument shapes adapted from [ScriptHook VI NativeDB](https://github.com/modpapi/scripthook-vi) via the local [ViceHook](https://github.com/0x000NULL/vicehook) headers, licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The subset used here has short local names and direct PengVIn argument packing. IDs were cross-checked with the installed PengVIn catalog, which credits [VISE](https://github.com/letilav0/VISE).
- The [turn task](https://gta6.gg/natives/0xF53C7A8EE2256CF5/) and [investigation task](https://gta6.gg/natives/0xF2D80404A37AEBAB/) are community-documented. The last investigation parameter takes flags. In a staged street test, value 2 produced an approach to the sound. The [weapon state lookup](https://gta6.gg/natives/0x272EFAD142263DCA/) has conflicting labels across databases. PengVIn identifies it as _IS_PED_CURRENT_WEAPON_SILENCED. Its low byte distinguished fitted and plain weapons in private gameplay trials.

- Fall detection uses the community references for [damage by entity](https://gta6.gg/natives/0xEEBC537984918413/), [source of death](https://gta6.gg/natives/0x147B8D736C3749B2/) and [time of death](https://gta6.gg/natives/0xCEE51675E1677E84/).

- The 33 model names and keys in `src/roles.h` were selected from Kerosene 0.14.5's Gangs, Security & Guards, and Military & Coast Guard categories. Tier and family assignments are local estimates.

Room filtering compares INTERIOR::GET_INTERIOR_FROM_ENTITY and INTERIOR::GET_ROOM_KEY_FROM_ENTITY. The installed PengVIn 1.10 catalog, VISE and ViceHook agree on the IDs. Kingpin Bowling reported distinct room keys in local trials.

All distances, timing and reaction rules are experimental gameplay choices for this mod.

The additional 106 keys in `src/sites.h` come from the installed Kerosene 0.14.5 Gangs list, filtered to cmp_, g_m_m_ and g_f_m_ model prefixes. Names such as cmp_bowl and cmp_kdock give test fixtures. The game can use other models. The extra population checks and crew inference are experimental. The installed PengVIn route/rush_hour.rs and script_hook.rs use the low byte for native flags. Villain Wear's ambient.rs and Kerosene's game.cpp document the nearby array and persistent character checks.

The Focus filter uses the PengVIn SDK’s staged call API. The local PengVIn source in `pengvin-game/src/planar_mirror.rs` documents the character type check. The six highlight values and the single call site were checked locally against game build 1.0.2.1.

For Visible only, PengVIn's `planar_mirror.rs` documents the 32 m sectors in entity positions. Camera and line checks use the installed PengVIn catalog and ViceHook signatures. Kerosene's `src/weapons.cpp` and NPC Traffic Reactions' `src/game.h` show the aligned shape test outputs and the completed result code.
