# SD card layout

SWIRL uses the same layout as GDEMU, GDMENUCardManager and openMenu. A card set up by any of them works
with SWIRL, and SWIRL does not stop you from going back.

```
SD card
├── 01/                 the menu disc: SWIRL (GDI with 5 tracks)
├── 02/                 first game disc
├── 03/                 next game disc, and so on (no gaps: GDEMU stops at the first gap; up to 9999)
├── GDEMU.INI           GDEMU settings (optional)
├── SWIRL/              Card Manager's working files (never read by the Dreamcast)
└── SWIRL_BACKUP/       previous menus and their manifests, removed games, VGA patch undo files
```

## Game folders (02 and up)

Each game disc is one folder holding a `.gdi` with its tracks, or a `.cdi`, `.mds` or `.ccd` image.
Multi disc games use one folder per disc. SWIRL reads each disc's serial number from the image, which is
how art, info and names are matched.

Card Manager never changes the files inside a game folder once the game is on the card, with one exception:
a VGA patch you asked for changes a few bytes of a GDI in place, keeps the original bytes in
`SWIRL_BACKUP/patches/` and writes a `patches.txt` note in the game folder saying what was applied and when.
Removing a game moves its folder to `SWIRL_BACKUP` and renumbers the folders after it. Games are copied in as
`NN.part` and renamed when complete, so a half copied game never looks like a real one.

The Virtual Folder Bundle's `name.txt`, `serial.txt`, `type.txt` and `disc.txt` in a game folder are read and
carried; `type.txt` saying `other` sends that entry to the console's own menu instead of the game loader.

## The menu disc (folder 01)

Folder `01` is a small GD-ROM image that GDEMU boots first. Inside it:

| File | Used for | Needed |
|---|---|---|
| `1ST_READ.BIN` | The SWIRL program | Yes |
| `OPENMENU.INI` | The list of games: folder, name, serial, disc, region, VGA, date | Yes |
| `BOX.DAT`, `ICON.DAT` | Box art, large and small (openMenu format) | Optional |
| `BOX_EX.DAT`, `ICON_EX.DAT` | Extra art (openMenu format) | Optional |
| `META.DAT` | Descriptions, players, genres, accessories, VMU blocks, online (openMenu format) | Optional |
| `VMU.DAT` | The picture each game shows on the VMU | Optional, added by SWIRL |
| `SHOT.DAT` | Two screenshots per game | Optional, added by SWIRL |
| `BGM.ADP` | Menu music (AICA ADPCM). `BGM2.ADP` to `BGM9.ADP` are further tracks, played in order (2.15) | Optional, added by SWIRL |
| `COLLECT.TXT` | Your own collections | Optional, added by SWIRL |
| `LOGO.VMU` | Your own VMU logo | Optional, added by SWIRL |
| `THEME/` | openMenu themes. SWIRL takes the Sega Dreamcast logo for its header from `THEME/NTSC_U/BG_U_L.PVR`; Card Manager adds that one file from openMenu's release when it is missing | Optional |
| `PELICAN.BIN` | CodeBreaker, for the "Play with CodeBreaker cheats" option. Added from Card Manager's Art and info page | Optional |
| `LAUNCH.DAT` | The Start with and Video chosen for games in Card Manager's Edit window, one byte per slot, and the top of a VMU block range typed there, one more byte per slot (2.18). Without it every game starts as System says | Optional, added by SWIRL |
| `HDRLOGO.PVR`, `HDRLOGOA.PVR` | The header logo in orange, blue and red (2.15, red from 2.18), and the same without its white ground (2.18) | Optional, added by SWIRL |
| `BLEEM.BIN` | Bleem, for PlayStation discs. Added from Card Manager's Art and info page, or kept from a GDMENU disc | Optional |
| `GDEMUNFO.TXT` | Notes which tool made the disc | Optional |
| `LANG.DAT` | The menu's translations (2.16) | Optional, added by SWIRL |
| `BG/BG.DAT`, `BG/BGnn.PVR` | Your backdrop pictures (2.17) | Optional, added by SWIRL |
| `META_DE.DAT`, `META_FR.DAT`, `META_ES.DAT`, `META_IT.DAT`, `META_PT.DAT` | Game descriptions in each language, same layout as `META.DAT`, written for the games Card Manager has text for (2.17) | Optional, added by SWIRL |

Every optional file can be missing: SWIRL shows what it has and falls back gracefully.

## SWIRL folder

Card Manager keeps your edits here so they survive menu rebuilds and moving the card between PCs:

| File | Holds |
|---|---|
| `games.json` | Names, details and art choices you made in the Edit window |
| `art/` | Box art, VMU screens and screenshots you uploaded |
| `collections.json` | Your collections, each with its rule when it has one (2.17) |
| `card.json` | The card's name, if you gave it one (2.17) |
| `menu.json` | What the menu in `01` was built from, so the window can say which changes are still waiting (2.17) |
| `BG/` | Your backdrop pictures and their index (2.17) |
| `BGM.ADP` | Your own menu music, converted. `BGM2.ADP` to `BGM9.ADP` are further tracks; each `BGMn.TXT` remembers the file a track came from |
| `BLEEM/BLEEM.BIN` | Your own Bleem, put on the menu disc at every Update SWIRL (2.18). `BLEEM.NONE` and `CODEBREAKER.NONE` mark that you removed it |
| `BGM.THEME` | Marks that you chose the SWIRL theme music |
| `card-id.txt` | A random ID so PC backups of this card are recognised |
| `legacy_ini.json` | Keys from an openMenu or GDMENU `OPENMENU.INI` that SWIRL does not use, kept by product and written back |
| `vfb-folders-imported.txt` | Marks that the Virtual Folder Bundle's virtual folders were made into collections once |

## SWIRL_BACKUP folder

| Folder or file | Holds |
|---|---|
| `01_original_<menu>_YYYYMMDD_HHMMSS` | The menu that was in `01` before SWIRL (openMenu, GDMENU, the Virtual Folder Bundle). Never pruned. **Backups > Go back to openMenu** puts it back. |
| `01_YYYYMMDD_HHMMSS` | A previous menu, kept by every install. **Backups > Restore** puts it back. The newest few are kept. |
| `<name>.json` | The manifest next to each menu backup: which menu, when, why, every file's size and which game was in which slot. Restore checks it. |
| `removed_...` | Games you removed. Delete them from the Backups page to free the space. |
| `patches/<folder>/<patch>.undo` | The original bytes of a VGA patch applied to that game folder. **Remove VGA patch** puts them back and renames the file `.undone`. |
| `patches/<folder>/skip` | Marks that you removed the patch by hand, so Card Manager does not apply it again by itself |
| `DISCDB_....JSON`, `.TXT` | A Virtual Folder Bundle database that could not be read, set aside with a note |

## What the Dreamcast writes

Nothing on the SD card. Favorites, history, launch options and settings go to your VMU as `SWIRL.DAT`, with
`SWIRL.BAK` as the second copy: a save writes the new copy under the other name, checks it, then retires the old
one. openMenu's own settings (style, theme, sort) stay in `OPENMENU.CFG`, in openMenu's version 1 format.
