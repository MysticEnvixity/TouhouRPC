# TouhouRPC

TouhouRPC is a program that creates a Discord Rich Presence status for Touhou games.

This repository is a fork of [TouhouRPC by TheBakaRem](https://github.com/TheBakaRem/TouhouRPC). The Touhou 19 support and other changes in this fork were written with AI assistance (Freebuff).

## DLL files
Make sure the *discord_game_sdk.dll* file is in the same folder as the *TouhouRPC.exe* executable before executing it. If it doesn't, an error message will show up and the program will close.
- You can use the .dll file available in the *ExternalLibs* folder of this repo. Use the x86 or x64 version depending on which platform you used when compiling the program.
- You can also use the .dll file available in the Discord Game SDK zip file provided by Discord. You will find the dlls under the *lib* folder. ([Link to their documentation here.](https://discordapp.com/developers/docs/game-sdk/sdk-starter-guide))


## Supported games
- Touhou 06 - Embodiment of Scarlet Devil
- Touhou 07 - Perfect Cherry Blossom
- Touhou 08 - Imperishable Night
- Touhou 09 - Phantasmagoria of Flower View (executables: `th09.exe` and `th09e.exe`)
- Touhou 09.5 - Shoot the Bullet
- Touhou 10 - Mountain of Faith
- Touhou 11 - Subterranean Animism
- Touhou 12 - Undefined Fantastic Object
- Touhou 12.5 - Double Spoiler
- Touhou 12.8 - Great Fairy Wars
- Touhou 13 - Ten Desires
- Touhou 14 - Double Dealing Character
- Touhou 14.3 - Impossible Spell Card
- Touhou 15 - Legacy of Lunatic Kingdom
- Touhou 16 - Hidden Stars in Four Seasons
- Touhou 17 - Wily Beast and Weakest Creature
- Touhou 18 - Unconnected Marketeers - Trial v0.02a (you must name the game "th18tr.exe")
- Touhou 18 - Unconnected Marketeers
- Touhou 19 - Unfinished Dream of All Living Ghost (v1.00a and v1.10c)
  - Story and Versus presence. The details line shows `Story - Stage N`, `Versus - Round N`, or `Versus - Victory` / `Versus - Defeat` when a match ends.
  - In Story mode the state line shows both characters with lives/bombs, for example `Ran (5/3) vs Sanae (0/3)`. When the player has 0 lives, the state shows `Game over`.
  - In Versus mode the state line shows the round score and lives/bombs, for example `Reimu 2 - 1 Marisa (2/3 vs 2/3)`. The number before the slash is lives, and the number after the slash is bombs.
  - The large image shows the selected character portrait with `Shot: <character>` hover text.
  - Story mode shows the difficulty badge and full difficulty hover text. Versus mode has no small badge.
  - Menus show `On the title screen`, `Changing options`, `Viewing achievements`, `Viewing the manual`, `Preparing to play`, and `In the music room:` with the selected track name.
  - Touhou 19 uses a built-in Discord application ID, so no Discord setup is needed. The Discord Developer Portal app name is limited to 32 characters, so the app name can differ from the full game title.
  - Touhou 19 has no Extra Stage and no replay mode, so those states are not used.
  - The v1.00a menu offset is taken from the same menu object layout as v1.10c. It was not tested with a v1.00a executable here.
- Touhou 20 - Fossilized Wonders (v1.00a)

If you want to see other games or fangames supported, contributions are welcome!

## Display examples
![Th17 Example - Fighting](https://relick.me/touhourpc/1-wbawc-playing.png)

![Th07 Example - Menu](https://relick.me/touhourpc/2-pcb-menu.png)

![Th13 Example - Spell Card Practice](https://relick.me/touhourpc/3-td-spellcard.png)

![Th14 Example - Music Room](https://relick.me/touhourpc/4-ddc-musicroom.png)

![Th17 Example - Stage Practice](https://relick.me/touhourpc/5-wbawc-practicing.png)


## Additional notes
This program supports games patched using the [Touhou Community Reliant Automatic Patcher](https://github.com/thpatch/thcrap). It also supports games using the vpatch.

## License
TouhouRPC is licensed under the [GNU General Public License v3.0](LICENSE).
