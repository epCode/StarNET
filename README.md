# StarNET

A roguelike set on Tatooine, for one player or many. You are nobody, you have a
cheap weapon, and Jabba the Hutt owns the planet. Change that.

StarNET is made out of [TomeNET](https://www.tomenet.eu/) 4.9.3.

## Start it (Linux)

1. Install what it needs.

   Arch:

       sudo pacman -S --needed base-devel clang ncurses libx11 libxcrypt xorg-xset

   Debian or Ubuntu:

       sudo apt install build-essential clang libncurses-dev libx11-dev libcrypt-dev x11-xserver-utils

2. Run this in the StarNET folder:

       ./play.sh

   The first time it builds the game, which takes about a minute. After that it
   starts right away. It runs the server in the background and opens the game.
   Leave with CTRL+Q and then Q. The server saves everything and stops.

3. Type any account name and password. That creates your account. Then press `N`
   for a new character.

Press `?` twice in the game to read the guide, or open `StarNET-Guide.txt`. The
guide has a chapter about what comes after the victory, with a warning in front.

## Fonts and windows

The game draws walls, terrain, named creatures and all items as little pictures.
The font is Tangar's picture font with StarNET's own item and monster pictures added. It
comes with the game in 23 sizes, from `5x8tg` to `24x36tg`, so you do not have to
install any fonts.

- Stims, datachips, emitters, modules, field generators, cuffs, pendants and cactus
  fruits look plain until you know what they do. Then they show a symbol, like a
  cross for healing. A bright symbol on a dark label means it is bad for you.
- If you already play TomeNET with your own font, the first start takes over the
  windows and fonts from `~/.tomenetrc`. Your name and password are not copied.
- Fonts in `~/.fonts` work too, if that folder has a `fonts.dir` file.
- Change the font in the game with `=` and then `f`. `CTRL+Q` saves it.
- For plain letters, pick a font without `tg`, like `10x20`. To turn only the item
  pictures into letters, switch on the option `ascii_items` (`=` and then `/`).
- Which picture belongs to what is in `lib/user/font-custom-12x24tg.prf` (one file
  for each size).

## Sound and music

Blasters, lightsabers, the Force, droids, explosions and gadgets have their
own sounds. They come with the game, in `lib/xtra/starnet-sounds`:

- Press `=` and then `n` to listen to every sound, turn it off or change its volume.
- To use another sound, put an OGG or WAV file into that folder and write its name
  into `sound.cfg` there. Better still, make a `my-sounds.cfg` next to it that lists only
  your own choices: it wins over `sound.cfg`, and updates of the game never touch it.
- Every gun has a sound slot of its own (`gun_dl44`, `gun_e11` ...). A gun without one
  uses the sound of its kind.
- Every lightsaber keeps a number forever, and each number can have its own set of sounds
  (`saber_swing.17`). Shots can also sound different from far away (`gun_e11.far`), and
  echo differently in caves, forests and canyons. The top of `sound.cfg` explains all sets.
- `credits.txt` says who made them. All of them are public domain (CC0).

The other sounds and the music are not part of StarNET, because they are too big.
They come from the same packs as TomeNET's:

- If you have TomeNET with sound, copy the contents of its `lib/xtra/sound` and
  `lib/xtra/music` folders into the same folders here.
- Or download the sound pack and the music pack (.7z files) that TomeNET's makers link
  in [their forum](https://tomenet.eu/phpBB3/viewtopic.php?p=462), put them into the
  StarNET folder, and press `=` and then `I` in the game. This needs the `7z` program.

`CTRL+U` opens the volume settings.

Every town, landscape and dungeon can have music of its own, and so can most bosses.
`tools/music/tracks.tsv` lists all tracks. To use your own music:

- Put OGG files into a folder in `lib/xtra/music`.
- Write into `lib/xtra/music/assignments.tsv` which file belongs to which track, one per
  line: the track, a tab, the file.
- Run `python3 tools/music/place.py`. It needs `ffmpeg`. It makes copies that are all
  equally loud, writes `music.cfg`, and makes `lib/xtra/music/listen.html`, where you can
  listen to every track.

If a place has no music for the night, the piece of the day goes on. Music packs for
TomeNET still work: the old names stand for the places that replaced them.

## Play with friends

One person runs `./play.sh server`. The others run `./play.sh ADDRESS`, for
example `./play.sh 192.168.1.20`. The port is 18348 (UDP and TCP).

The account named `Dungeonmaster` is the administrator, so create that one first
if other people can reach your server.

## What the letters mean

If you play with letters instead of pictures:

| Letter | Item | Letter | Item |
|---|---|---|---|
| `7` | pistols | `L` | rifles, from the carbine to the rocket launcher |
| `=` | power packs | `%` | charges and flash bombs |
| `\|` | lightsabers | `/` | two-handed lightsabers, pikes, spears |
| `\` | vibroblades, batons, hammers, digging tools | `{` | throwing discs |
| `[` | hard armour | `(` | soft armour and cloaks |
| `]` | helmets, visors, gloves, boots | `)` | shields |
| `"` | cuffs and pendants | `~` | lights, crates, bags |
| `!` | stims, fuel, acid | `+` | datachips (and closed doors) |
| `-` | emitters and modules | `_` | field generators |
| `#` | Jedi holocrons (blue) | `^` | Sith holocrons (red) |
| `*` | holocrons for both sides (yellow), droid parts, chemicals | `&` | components |
| `?` | notes and deeds | `,` | food |

The color shows what an item is made of: durasteel is gray, wood is brown, beskar is
light blue. Lightsabers show their blade.

## Useful to know

- Run `./play.sh text` to play inside the terminal, without a window.
- `./play.sh build` builds the game again. After a `git pull` this happens by itself.
- Characters are in `lib/save`, the server settings in `lib/config/starnet.cfg`,
  the window settings in `~/.starnetrc`.
- Options, macros and windows are saved automatically while you play. Options and
  macros belong to one character (`lib/user/<name>.opt` and `.prf`), the windows are
  the same for all. A `.bak` file next to them is the version from before your last
  session with changes.
- To start over with a new world, delete everything in `lib/save` except
  `delete.me`.
- Most of the game is data: monsters, items, dungeons and towns are text files in
  `lib/game`, techniques of the Force are Lua files in `lib/scpt`.

## Licence and thanks

TomeNET was made by C. Blue, Mikael, Kurzel, the_sandman, Evileye, Jir, DarkGod
and many others, and goes back to MAngband, PernAngband, Angband and Moria. Their
licence is in `COPYING`: you may copy and change this game, but not sell it.
The picture font is by Tangar Igroglaz. The pictures of items and
most named monsters were drawn for StarNET; their source is in `tools/item-pictures`
and `tools/monster-pictures`.

This is a fan project. Star Wars belongs to Lucasfilm, and nobody here is
connected to them.
