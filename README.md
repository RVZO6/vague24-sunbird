# Vague24 for Sunbird

[system24](https://github.com/refact0r/system24)'s terminal layout in the
[Vague](https://github.com/vague-theme/vague.nvim) palette, for Discord's native
client through [Sunbird](https://github.com/sunbird-tools/sunbird).

Labelled panels with solid frames, square corners and JetBrains Mono.

Made and tested on macOS (Apple silicon) with Discord 2.0.101652 and Sunbird
2026.12.21. It targets Discord's native element IDs, which can change with an
update. Not affiliated with Discord, Sunbird, system24 or Vague.

## Install the theme

```sh
git clone https://github.com/RVZO6/vague24-sunbird
cd vague24-sunbird
T="$HOME/Library/Application Support/libdiscord/sunbird/themes"
mkdir -p "$T/fonts"
cp vague24.theme.css "$T/"
cp font/VagueMono.ttc "$T/fonts/"
```

Then pick Vague24 in Sunbird's Themes settings.

## Square icons (optional)

A theme can't reach the shapes Discord cuts server icons, avatars, status badges,
speaking rings and folders into. `plugin/` is a small native plugin that makes them
square. Apple silicon only, and it needs Xcode's command line tools.

```sh
plugin/build.sh
cp plugin/vague24-squares.js "$HOME/Library/Application Support/libdiscord/sunbird/plugins/"
```

Restart Sunbird, allow the plugin's native code, then accept the restart it offers.

**Native code can do anything Discord can, including read your messages and token.**
Read [`square.c`](plugin/square.c) before you allow it. It finds three of Discord's
functions by signature and hooks them. On a Discord build it doesn't recognise, it
logs a warning and leaves those shapes round.

Hooking the client is at your own risk: Discord's terms don't allow modified clients.

## Known gaps

- Images in messages keep their rounded corners.
- Speaking rings were checked with a forced ring in the member list, not yet in a
  live call.

## Building

- `tools/gen.py` joins `theme/` into `vague24.theme.css`. Edit `theme/`, not the output.
- `font/mkfont.py` builds the font: JetBrains Mono with -0.336px letter-spacing at 16px
  built in, since native text has no letter-spacing.
- `plugin/test.c` checks the plugin's mask logic: `clang -o /tmp/t plugin/test.c && /tmp/t`.
- `plugin/sig.py` regenerates `sigs.h` for a new Discord build.

## Licence

MIT. The font is under the SIL Open Font License. See [LICENSE](LICENSE).
