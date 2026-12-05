# Using SWIRL

SWIRL starts when the Dreamcast boots from the GDEMU. It fades in once the first box art and the music
are ready, and the VMU shows the SWIRL logo.

## Controls

| Button | What it does |
|---|---|
| L / R | Switch between Home, Library, Collections and System |
| D-Pad | Browse |
| A | Play (Home) or open (Library, Collections) |
| X | Game page (Home), change sort (Library), launch options (game page) |
| Y | Add or remove a favorite |
| B | Back |
| Start | Jump to System |
| Down on Home | Surprise me: spins to a random game. With System > Home up / down set to Skip 5 games, Up and Down move five games along the row instead |
| Left at the first game, Right at the last (Home) | Goes round to the other end of the row |
| Keyboard (Library) | Type a name to jump to it |
| A + B + X + Y + Start while playing | Reset back to SWIRL (from games that route the reset through the BIOS, see [Getting back to SWIRL](#getting-back-to-swirl-from-a-game)) |

The Sega Dreamcast logo sits at the top left of every screen. It comes from openMenu's theme on the
menu disc, which Card Manager adds when a card does not have it.

## Home

![Home](images/swirl-home.png)

The game you played last, with its box art, genres, players, description and buttons. The row below starts
with your recently played games, then the rest of the library from A to Z. Press **A** to play, **Y** to
favorite, **X** for the game page. Press **Down** for Surprise me.

## Library

![Library](images/swirl-library.png)

Every game as a 6 by 3 grid of covers. **X** changes the sort: name, recently played, most played or
release year. With a Dreamcast keyboard plugged in, type to jump to a game. **A** opens the game page.

## Collections

![Collections](images/swirl-collections.png)

Collections are built from your library and your play history:

- **All Games**, **Favorites**, **Recently Played**, **Most Played**
- **Party Night (3+)**, **Online**, **Light Gun**
- One collection per genre (Action, Racing, Fighting and so on)
- **VGA Compatible**, **Imports**, **Homebrew & Other**
- Your own collections, made in SWIRL Card Manager

Collections with no games are hidden. **Up / Down** picks a collection, **Right** moves into its games.

## Game page

![Game page](images/swirl-detail.png)

Release year, region and folder, tags, the full description, up to two screenshots, what the game shows on
the VMU and how many VMU blocks it needs, and how often and when you last played it. Multi disc games show
a disc picker.

### Launch options

![Launch options](images/swirl-launch-options.png)

Press **X** on the game page. Every game already starts region free and in VGA, so you only need this for a
game that misbehaves or that you want to start differently:

| Option | Choices |
|---|---|
| Region | Game default, Japan, USA, Europe |
| Video | Force VGA, Game default |
| Start with | Animation and SEGA (the default), Straight to the game, Boot animation, SEGA screen |
| Reset to defaults | Clears the options for this game, so it follows the System defaults again |

Choices are saved per game on your VMU, and the game page then shows **Options (custom)**.

Games start with the boot animation and the SEGA screen, as they do from openMenu and GDMENU. That is how every
game was tested by its makers, and some rely on what the BIOS sets up during the SEGA screen. **Start with:
Straight to the game** skips both for one game. To change it for every game at once, use **System > Start games
with** and **System > Video**: a game with its own options keeps them, every other game follows the System
choice.

### Games with no VGA mode

A few games (Hydro Thunder is one) have no VGA output of their own. Over a VGA cable they reach the SEGA screen
and then the display says **no signal**: the game is running, in a mode the display cannot show. SWIRL Card
Manager carries community VGA patches for such games and applies them in place on the card, a few bytes with an
undo. The first time a card holds one, the SD card page asks how your Dreamcast is connected. Without the patch,
set **Video: Game default** on that game and play it over a TV. See [Card Manager](CARD_MANAGER.md#games-with-no-vga-mode).

### When a launch comes back

SWIRL never waits for ever on the GDEMU. If the drive does not answer the image change within three seconds, or
the game's disc does not become ready within ten, SWIRL switches back to the menu disc and says why:
**GDEMU did not answer the image change** or **The disc did not become ready**. A launch that would write over
the loader's memory stops with **Out of memory: switch the console off and on**. If the menu disc does not come
back either, SWIRL stops on a report screen (see [Diagnostics](#diagnostics)). A launch that came back is
counted as a warning under **System > Diagnostics**.

**Play with CodeBreaker cheats** starts the game through CodeBreaker. SWIRL can't include CodeBreaker, so
add your own `PELICAN.BIN` once in SWIRL Card Manager (**Art and info > CodeBreaker**) and run **Update
SWIRL**; until then the option is greyed out. The Start with and Video a game begins with can also be set from the PC, in the game's Edit window in Card Manager; the options here then say **Options (custom)** and whatever you change on the console wins. PlayStation discs are started through Bleem when `BLEEM.BIN` is on the menu disc: SWIRL can't include Bleem either, so add your own once in Card Manager (**Art and info > Bleem**) and run **Update SWIRL**.

## System

![System](images/swirl-system.png)

Left and right change a setting; **A** runs an action.

Changes save to the VMU by themselves. A banner at the bottom shows where that is: "Unsaved changes. Saving in
3", then "Saving... please wait", then "Saved to VMU" (or why it couldn't save). Wait for "Saved to VMU" before
switching off. **Menu style** is the exception: pick a style with left and right, then press **A** to switch.
It saves straight away.

| Setting | Choices |
|---|---|
| Menu style | SWIRL, Classic list, Classic grid, GDMENU. Press **A** to switch (it saves at once); a style picked but not switched to is dropped when you leave the row. The Classic styles use openMenu's theme files, which **Update SWIRL** adds; without them the setting says "needs Update SWIRL". Hold **Y** while the Dreamcast starts, until SWIRL appears, to go back to SWIRL |
| Accent colour | Orange, Blue, Green, Pink, Purple, Red, Gold, Teal |
| Backdrop | Cover colour, Night, Seasonal, Tide, Spiral, Starfield, Embers, Horizon, then your own pictures by name. See [Backdrops](#backdrops) |
| Backdrop motion | On, Off. Off holds every backdrop still (Seasonal's snow and leaves too) |
| Picture dim | Only while one of your pictures is the backdrop: how much it is darkened, 0 to 10 |
| Header logo | By region (blue on a European Dreamcast, orange elsewhere), Orange, Blue (Europe), Red (the swirl of the American console). Needs a card updated by Card Manager 2.15 or newer, and 2.18 or newer for Red; older cards have the orange logo only |
| Logo background | White (the logo on its white plate) or None (the logo straight on the header, with light lettering). Needs a card updated by Card Manager 2.18 or newer |
| Picture quality | High, Standard |
| TV refresh | 60 Hz, 50 Hz. Only on a European Dreamcast with a TV cable (composite, S-Video or RGB SCART): the menu runs at 60 Hz (PAL60) unless you pick 50 Hz, which some TVs show with better colour (100 Hz CRTs among them). Applies the next time SWIRL starts; at 50 Hz the menu has thin black bands at the top and bottom. Hold **B** while the Dreamcast starts to go back to 60 Hz. Games are not affected: each runs at the refresh it chooses |
| Menu music, Music volume | On or off, 0 to 10 |
| Navigation sounds, Sound volume | On or off, 0 to 10 |
| Start on | Home, Last played game |
| Home shows | Recent, then all games (the ten you played last, then the whole library); Recently played (only those ten); Favorites. Until you have played a game or marked a favorite, Home shows all games |
| Home order | The order of Home's games: Name, Recently played, Most played, Release year or Card order, the same choices as the Library's sort |
| Home up / down | Library, Surprise me (Up opens the Library, Down spins to a random game) or Skip 5 games (Up and Down move five games along the row) |
| Clock | 12 hour, 24 hour (uses the Dreamcast's own clock) |
| Language | Console setting, English, Deutsch, Français, Español, Italiano, Português. See [Languages](#languages) |
| Rumble on launch | On, Off |
| Start games with | Animation and SEGA, Boot animation, SEGA screen, Straight to the game. What every game starts with unless it has its own Start with |
| Video | Force VGA, Game default. The same, for Video |
| VMU beep on save | On, Off |
| VM2 / VMU Pro game cards | On, Off (on by default). See [VM2 and VMU Pro](#vm2-and-vmu-pro) |
| Screen saver | On, Off (on by default) |
| Screen saver style | Cover drift, Game showcase, Swirl, Bouncing logo, Dim the screen |
| Start screen saver | After 1 to 30 minutes (5 by default) |
| Preview screen saver | Shows the chosen style now |
| VMU saves | Lists the saves on each memory card; **Y** copies a save to another card, **X** deletes it. This is how SWIRL's own settings move to a new VMU, see [Where your settings live](#where-your-settings-live) |
| Save settings to VMU | Saves now (SWIRL also saves on its own). Shows where your settings are saved, for example "Saved on VMU A1", or why they aren't yet |
| Controller test | Shows every button and stick |
| Exit to Dreamcast BIOS | Leaves SWIRL |
| Diagnostics | The warnings since power on, in plain words with a code, and **A** for the whole report as QR codes (see [Diagnostics](#diagnostics)) |

The panel on the right shows how many games, favorites and launches you have, and **About SWIRL** with the version
and how many warnings Diagnostics holds.

## Backdrops

What SWIRL draws behind the menu. All of them keep the cover art and the text as the focus: nothing bright,
nothing fast, and the left of the screen always stays dark enough to read.

- **Cover colour**: a soft glow in the selected game's colour. The original.
- **Night**: a deep blue glow whatever the game.
- **Seasonal**: the month picks the colours and what falls: snow in winter and at the holidays, petals in
  spring, leaves in autumn. It also follows the clock: a warmer tint at dawn and dusk, a sun or a moon
  crossing the top of the screen, fireflies on summer nights, rain in April and November, mist in March and
  October. Seasonal sets the accent colour too.
- **Tide**: soft bands of the game's colour drifting along the bottom.
- **Spiral**: a faint slow swirl of dots in the accent colour, low on the right.
- **Starfield**: a slow night sky with a shooting star every half minute or so.
- **Embers**: warm sparks rising from the bottom in the accent colour.
- **Horizon**: the blue and white of the Dreamcast's own start up screen, as a lit floor along the bottom.
- **Your pictures**: any picture you added in Card Manager (Look and sound, Backdrop pictures) is listed by
  its name after the built in backdrops. SWIRL's glow and shading are still drawn over it so the menu stays
  readable, and **Picture dim** darkens it (the starting value is the one chosen in Card Manager). A picture that cannot be read (missing, damaged, the wrong
  size) shows as "(not usable)" and Cover colour is drawn instead; fix it in Card Manager and run Update
  SWIRL.

**Backdrop motion** Off stops every one of them at a good looking frame, for anyone who finds movement
behind the menu distracting or shares a room with the TV.

## Languages

SWIRL's menus and messages can be shown in English, German, French, Spanish, Italian or Portuguese. **System >
Language** picks one. **Console setting** (the default) follows the language set in the Dreamcast's own
settings screen; a Dreamcast set to Japanese, or to a language SWIRL doesn't have, shows English.

The translations travel on the card in LANG.DAT, which **Update SWIRL** in Card Manager 2.16 or newer writes.
A card last updated by an older Card Manager has no LANG.DAT: the Language row still lists every language,
with "(not on this card)" after the ones it can't show, and SWIRL stays in English until the card is updated.

What changes with the language: every menu, message, hint, the built in collection names (Favorites, Party
Night, the genres), the sort names and, from 2.17, the game descriptions. What doesn't: game names (they are
what the card holds), the names of your own collections, the Classic list, Classic grid and GDMENU styles
(openMenu's, in English), and the Diagnostics report itself (its QR codes are decoded by Card Manager, in
English, so a bug report reads the same wherever it comes from).

### Descriptions in your language

Card Manager 2.17 writes a description file per language beside META.DAT (META_DE.DAT, META_FR.DAT,
META_ES.DAT, META_IT.DAT, META_PT.DAT). The text comes from the translation pack built into Card Manager, 483
titles translated from the community descriptions, or from your own words typed in the game's Edit window,
which always win. SWIRL loads the file for the language in use and shows a game's translated description on
Home, in the Library and on the game page; a game with no translated text shows its English description, and
changing the language in System switches at once. A description file that cannot be read gives warning W22
and English descriptions. META.DAT itself is unchanged, so other tools read the card as before.

The choice is saved with the rest of your settings on the VMU. If the translations have a mistake, the strings
are in the SWIRL repository under swirl/lang, one file per language; corrections are welcome.

## Diagnostics

![Diagnostics](images/swirl-diagnostics.png)

SWIRL keeps a log of what it does from power on and counts anything that goes wrong without stopping it.
**System > Diagnostics** lists those warnings in plain words with a code, the count and the first detail. With
nothing to report it says **No warnings since power on**. The codes are:

| Code | Plain words |
|---|---|
| W01 | A save to the VMU failed |
| W02 | SWIRL.DAT on the VMU was damaged |
| W03 | A picture on the SD card could not be used |
| W04 | OPENMENU.INI has lines SWIRL could not use |
| W05 | The GDEMU did not answer |
| W06 | A game did not start and SWIRL came back |
| W07 | A memory card answered after start up |
| W08 | SWIRL's memory reached the loader's line |
| W09 | OPENMENU.CFG on the VMU was damaged |
| W10 | META.DAT could not be used |
| W11 | A theme file on the SD card could not be used |
| W12 | A game has more discs than SWIRL shows |
| W13 | No room on the VMU for SWIRL's save |
| W14 | A DAT file on the SD card could not be used |
| W15 | Not enough video memory for the pictures |
| W16 | A controller port did not answer at start up |
| W17 | A start up step failed |
| W18 | The saved style needs theme files this disc lacks |
| W19 | The menu disc could not be read |

Press **A** there for the whole report as QR codes: scan each one with your phone, or photograph the screen, and
bring them to **Report a problem** in Card Manager. **A** turns the page, **B** goes back to the menu. After a
crash, or when the menu makes no progress for 12 seconds, the codes are on the screen already and take turns by
themselves. Hold **X** while the Dreamcast turns on for the start up log the same way. The report holds no game
names beyond the last few steps. The format is in [DIAGNOSTICS.md](DIAGNOSTICS.md).

## Screen savers

![Screen savers](images/swirl-screensavers.png)

After the chosen number of minutes without a button press, SWIRL starts the screen saver. Any button brings
the menu back, and that press does nothing else.

## The VMU screen

The VMU shows the picture for the game you're on. At power on and on the System tab it plays an animated SWIRL
logo (or animates your own logo, if you added one with Card Manager). When settings are saved it follows the
banner on the TV: a 3, 2, 1 countdown, "saving", then a tick and SAVED, or a cross with the reason if the save
didn't work.

## Getting back to SWIRL from a game

Hold **A + B + X + Y** and press **Start**. It brings you back to SWIRL only from games that route the reset
through the BIOS: Crazy Taxi, Sonic Adventure and most Sega titles. Games that reset to their own title screen
(18 Wheeler, AeroWings, Hydro Thunder and most arcade ports) never call the BIOS, so nothing SWIRL can do
catches them; switch the console off and on. It needs `reset_goto = 1` in `GDEMU.INI`, which Card Manager sets.

## VM2 and VMU Pro

A VM2, VMU Pro, USB4MAPLE or Pico2Maple can keep a separate memory card for each game. When you start a game,
SWIRL tells it which game it is (the Game ID), so it switches to that game's own card. SWIRL sends it only when a
game starts, after it has saved your settings, and only to these devices; a standard VMU is never sent anything.
A device that is busy or silent cannot hold up a game: SWIRL waits about a second in total, then starts it.
It is on by default. Turn it off in **System > VM2 / VMU Pro game cards** to keep one card for everything. The
Classic styles follow the same setting.

SWIRL keeps its own card on these devices, named `SWIRL` (openMenu and the Virtual Folder Bundle use one named
`openmenu` in the same way). When SWIRL starts it asks the device for that card and waits for it to switch (a
second or two), so favorites and settings are in the same place whatever game you reset out of. The first time
a device that already holds SWIRL's files on another card meets this version, SWIRL reads them there first and
carries them to the `SWIRL` card. Until 2.15, a reset out of a game left the device on that game's card and
SWIRL wrote fresh files there; those copies on game cards are harmless and can be deleted from the device.

A memory card that answers after start up (a VM2 still switching cards, a slow VMU) is read within eight seconds
instead of ignored until the next power on: the favorites and settings come back, and a saved Classic style
starts. Diagnostics counts it as W07.

## Where your settings live

SWIRL keeps your favorites, play history, launch options and settings on a memory card, never on the SD card.
Which card depends on what you have plugged in:

| Memory card | Where the files are | Moving to another card |
|---|---|---|
| Stock Sega VMU, or a plain third party memory card (no screen, or no card switching) | On that card, as `SWIRL.DAT` (favorites, history, settings) and `OPENMENU.CFG` (menu style, beep). SWIRL reads them from the first card that has them, and saves to that same card | A card without the files starts SWIRL with default settings, and SWIRL then saves fresh files to it. To keep your settings, copy `SWIRL.DAT` and `OPENMENU.CFG` to the new card first: with both cards plugged in, **System > VMU saves**, pick the card that has them, **Y** on each file, choose the other card, **A**. Then the new card can go in on its own. The Dreamcast's own file manager can copy them too |
| VM2, VMU Pro, USB4MAPLE, Pico2Maple (a card for every game) | On a card of SWIRL's own on the device, named `SWIRL`. SWIRL asks the device for it every time it starts, so it is the same card whatever game you reset out of. Games get their own cards as before | Nothing to do on the same device. The first time such a device meets SWIRL 2.15, the files are read from the card the device is on and carried to the `SWIRL` card by themselves. With **System > VM2 / VMU Pro game cards** off, the device stays on its default card and behaves like a stock VMU |
| Two or more cards at once | The first card (A1, A2, B1, ...) that holds the files; a card with none is left alone until there is nowhere else to save | Copy with **System > VMU saves** as above; SWIRL then uses whichever card it finds first |

Favorites, play history, launch options and SWIRL settings are saved as `SWIRL.DAT` on the first VMU with
space. Each save is written under the other of two names (`SWIRL.DAT`, then `SWIRL.BAK`, then `SWIRL.DAT`
again), read back, and only then is the older copy removed. A VMU pulled or a VM2 switching cards half way
through a save keeps the previous copy; SWIRL starts from the newest copy that reads back intact. Older SWIRL
builds read the file unchanged. A save needs room for the new copy on top of the one already on the card (2 to 8
blocks, more with a long history); a full card says **No space on VMU. Free N blocks in VMU saves**, and
**System > VMU saves** can delete a save to make room. Nothing is written to the SD card by the Dreamcast.

The menu style, theme, beep, sort, filter and multidisc settings are openMenu's and live in `OPENMENU.CFG`,
written in openMenu's own format (version 1) so openMenu and the Virtual Folder Bundle read it unchanged if
you go back to them. The first time SWIRL runs with a card it switches the style to SWIRL once and remembers
that in `SWIRL.DAT`; from then on the style in `OPENMENU.CFG` stands, whichever menu set it.

An entry whose type is `other` (an audio CD, or anything that is not a Dreamcast game, as the Virtual Folder
Bundle marks them) is selected on the GDEMU and then handed to the console's own menu, which plays or starts
it, instead of going through the game loader.
