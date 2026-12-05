# Questions people ask

Short answers for anyone new to SWIRL or to GDEMU. The longer story is in [Getting started](GETTING_STARTED.md),
[Using SWIRL](USING_SWIRL.md) and [Troubleshooting](TROUBLESHOOTING.md).

## Before you start

**What do I need?** A Dreamcast with a GDEMU (an original or a clone) in place of the disc drive, an SD card,
and a PC, Mac or Linux machine to run SWIRL Card Manager. Windows is the release; the Mac and Linux versions
are betas.

**Does it work with an IDE hard drive mod, a MODE, or the serial SD adapter instead of a GDEMU?** No. SWIRL is
a menu for GDEMU: it starts games by telling the GDEMU which folder to load. Other loaders (DreamShell on an
IDE or serial SD mod, MODE's own menu) work in a different way.

**Can I keep the GD-ROM drive?** Not together with a GDEMU: the GDEMU takes the drive's place.

**Do I need a custom or dual BIOS?** No. SWIRL runs on a stock console. A region free BIOS is not needed
either: every game starts region free from the menu.

**Does it change my games?** No. Game folders are never written by an update. The one exception is a VGA
patch you choose to apply to a game that has no VGA mode, and that can be undone.

## On the Dreamcast

**Does the console start straight into SWIRL?** Yes. The menu is the disc image in folder `01` on the card, so
the Dreamcast boots it like a game, after its own start up animation.

**Can I still get to the Dreamcast's own menu (clock, memory card manager, CD player)?** Yes: System >
Exit to Dreamcast BIOS.

**Can SWIRL change settings and manage saves?** System holds the menu's own settings (look, sound, language,
how games start). System > VMU saves lists the saves on each memory card and lets you copy or delete them.
The console's own settings (date, language, sound) stay in the Dreamcast's menu.

**"Every game boots in VGA." Does that mean I can't use a normal TV?** No. Force VGA does not switch the
console to VGA. It lets every game accept a VGA cable. Each game still looks at the cable that is connected,
so on a composite, S-Video, RGB SCART or RF cable you get the normal TV picture. If a game ever acts up on
your TV, press X on its page and set Video to Game default, or change it for every game under System > Video.

**The menu's colours look washed out on my European TV.** On a European console with a TV cable the menu runs
at 60 Hz unless you choose otherwise, and some TVs show that with weak colour. Set System > TV refresh to
50 Hz. See [Troubleshooting](TROUBLESHOOTING.md#on-the-dreamcast).

**Do I need a VMU?** No. Without one the menu works but forgets your favourites, history and settings when
you switch off. A VM2 or VMU Pro works too, and switches to each game's own card when the game starts.

**Can I use cheats?** Yes, with your own CodeBreaker: add its `PELICAN.BIN` once in Card Manager (Art and
info > CodeBreaker). PlayStation discs work the same way with your own `BLEEM.BIN` (Art and info > Bleem).
SWIRL can't include either program.

**Can I go back to openMenu or GDMENU?** Yes. Card Manager keeps the menu that was on the card before SWIRL
and puts it back from the Backups page.

## Something is wrong

Start with [Troubleshooting](TROUBLESHOOTING.md). If Card Manager cannot read a card, the Report a problem
page has the scan log. If the menu stops on the Dreamcast, it draws a report as QR codes that the same page
can read.
