# Changelog

SWIRL (the menu) and SWIRL Card Manager share one version number. Card Manager patch releases (2.11.1)
may ship without menu changes; the menu then keeps its major.minor version (2.11).

## [2.18.0-beta.2]

One fix to beta 1, found the first time the beta met a real card. Everything else, and the list of what I need checked, is under [beta 1](#2180-beta1) below and has not changed.

**Fixed: VMU block ranges nobody typed.** Beta 1 showed lines like "Needs 5 to 37 VMU blocks" and "Needs 3 to 134 VMU blocks" on game pages, and the same ranges in the Edit window's VMU blocks box. Beta 1 kept the top of a range in a spare byte of the game's info record, on the understanding that the byte was empty. In the community art and info database it is not: on my own card 20 of 52 games carry a stray value there. A range now comes only from what you type in the Edit window. It is kept with your other edits and travels to the Dreamcast in `LAUNCH.DAT` (now version 2), and the spare byte is never read or written.

**If you used beta 1:** Update SWIRL from this version and the wrong ranges are gone from the Dreamcast. If you saved a game in beta 1's Edit window while its VMU blocks box showed a range you had not typed, that range was saved as yours: open the game again and set the box back to the plain number.

**Tested on:** a copy of my own card's menu data (47 games, 53 discs) in the emulator: beta 1 shows "Needs 5 to 37 VMU blocks" for 18 Wheeler, this version shows "Needs 5 VMU blocks"; a range typed in the Edit window shows on that game's page and on no other. The Go suite with the range check rewritten (a stray byte is never a range; the range is on the disc in LAUNCH.DAT; the info record's spare byte stays clean) and the host checks with the version 2 reader. Still not on a console.

**Also:** the screenshots in the README and the docs are retaken from 2.18 with my own card's library.

## [2.18.0-beta.1]

The 2.18 beta, and a request for help. Everything below was built and proven in the emulator and the automated tests. None of it has run on a real Dreamcast yet, and some of it cannot be proven any other way: the emulator starts any game whatever the menu asks for. So this goes to the preview channel first, and 2.18.0 follows when the list under **What I need checked** has answers.

**What is in it:** your own Bleem on the menu disc; the red swirl and the logo without its white box; a Home that shows what you choose, goes round at both ends, skips five games and takes the Library's sorts; a game's Start with and Video set from the PC; VMU blocks as a range; Remove CodeBreaker taking it off the disc; a short [FAQ](docs/FAQ.md). The two preview entries below have every detail. This beta is preview 2 unchanged, plus this entry.

**How to get it:** Card Manager shows a green bar when a preview is up: click **Try the preview**, then **Update SWIRL** for your card. If you see no bar, tick **Tell me about preview versions** in **About**. Or download Card Manager from this release. Your games are not touched and the menu you had is kept on the card. To go back: **About > Back to the released version**, then **Update SWIRL**.

**Tested on:** Flycast with the 2.18 menu and the automated suites, as listed under previews 1 and 2. Not on a console. No game was started with settings from the PC, and no PlayStation disc was started through a real BLEEM.BIN.

### What I need checked

On any Dreamcast with a GDEMU, after Update SWIRL from this Card Manager:

1. **Start settings from the PC** (the one that matters most). In Card Manager open a game's Edit window, set **Start with** and **Video**, Update SWIRL. On the Dreamcast the game's Options should show your choice marked custom, and the game should start that way. Try one game set to Straight to the game and one set to Game default video.
2. **Bleem.** Art and info > Bleem, add your own BLEEM.BIN, Update SWIRL, start a PlayStation disc.
3. **Home.** Left at the first game and Right at the last go round. System > Home up / down: Skip 5 games. System > Home order: each of the five sorts. System > Home shows: Recently played and Favorites, after you have played and marked a few.
4. **The logo.** System > Header logo: Red. System > Logo background: None. Is the lettering easy to read on your screen, a CRT most of all?
5. **VMU blocks.** Type `10-38` in a game's Edit window; the game page should say "Needs 10 to 38 VMU blocks".
6. **CodeBreaker.** Art and info > Remove CodeBreaker, Update SWIRL: the option is greyed on the Dreamcast again.
7. **Nothing lost.** Your favorites, play history and settings from 2.17.1 are all there after the update, and still there if you go back.

On hardware I do not have:

- **A European console on a TV cable**: does System > TV refresh at 50 Hz fix washed out colour (from 2.17.1, still unconfirmed), and do the new System rows behave at both settings?
- **A VM2 or a VMU Pro**: settings and favorites kept across a game and an in game reset.
- **A clone GDEMU, or a card with 1000 games or more**: Home order and Skip 5 on a long row.
- **A 15 kHz CRT**: the red logo and the logo without its box.
- **Card Manager on a Mac or on Linux** (both still betas): the Edit window's new boxes and the Bleem panel.
- **German, French, Spanish, Italian, Portuguese**: the 50 new lines of text, read by someone who speaks the language.

**How to tell me:** an [issue](https://github.com/TheGlengineer/SWIRL/issues) or a [discussion](https://github.com/TheGlengineer/SWIRL/discussions), with the item number from the list, what you saw, and your setup: console region, video cable and display, GDEMU (original or clone, firmware), memory card, and which menu the card had before. "Item 3 works on a PAL console over RGB" is as useful as a bug. If something goes wrong, **Report a problem** in Card Manager turns the QR code from the Dreamcast, or a scan that failed, into text you can paste.

### Known limits

- The known limits of [2.17.1](#2171) still apply, and the list under preview 2 says what was left out of 2.18 and why.

## [2.18.0-preview.2]

The rest of what people asked for in the launch thread that can be built without new hardware, on top of preview 1 (which was never published): a Home you can move through faster and put in the order you like, the logo without its white box, a game's start settings from the PC, and VMU blocks as a range.

**Tested on:** Flycast with the 2.18 menu: the row going round at both ends; Up and Down skipping five games with the footer saying so; Home in release year order; Logo background None on the header; a game page saying "Needs 10 to 38 VMU blocks"; a game whose LAUNCH.DAT byte says Straight to the game and Game default showing exactly that in its launch options, marked custom. The Go suite with new checks for LAUNCH.DAT (every choice's byte, only the game the edit was made for, gone again with the last choice), the block range in the META record, the logo sheet without a ground, and Remove CodeBreaker taking it off the disc; the host checks with every bit of the settings byte and the LAUNCH.DAT reader; the Edit window driven headless (a bad range refused with a message, a range and both start settings saved and read back). Not on a console yet. No game was launched with settings from LAUNCH.DAT: the emulator starts any image whatever the settings say, so that part needs the console.

**What to test:** everything under preview 1, plus (5) Home: Left at the first game and Right at the last go round; System > Home up / down: Skip 5 games; System > Home order; (6) System > Logo background: None, after Update SWIRL; (7) in Card Manager, a game's Edit window: Start with and Video, Update SWIRL, then on the Dreamcast the game's Options show them and the game starts that way; (8) VMU blocks as `10-38` in the Edit window, then the game page; (9) Art and info > Remove CodeBreaker, Update SWIRL: the option is greyed on the Dreamcast again.

### Menu

- **Home goes round**: Left at the first game goes to the last, Right at the last goes to the first. Holding a direction still stops at the end. (ExultentPisces)
- **System > Home up / down**: Library, Surprise me (as before) or Skip 5 games, which makes Up and Down move five games along the row. (ExultentPisces)
- **System > Home order**: Name (as before), Recently played, Most played, Release year or Card order, the Library's own sorts. (ExultentPisces)
- **System > Logo background**: White (as before) or None, the logo straight on the header with light lettering. Needs the second logo sheet this Card Manager writes; the row is not offered without it. (_lnc0gnit0_)
- **A range of VMU blocks** on the game page: "Needs 10 to 38 VMU blocks" for a game that keeps several save files. (GoldenGuy444)
- **Start settings from the PC**: the menu reads `LAUNCH.DAT` from the menu disc and starts each game with the Start with and Video chosen for it in Card Manager. What you choose on the console still wins, Reset to defaults goes back to the PC's choice, and without the file nothing changes.
- The four new settings share the byte that holds TV refresh and Home shows; every bit of it now has a meaning. A 2.17.1 menu keeps TV refresh and Home shows and drops the rest.

### Card Manager

- **Edit window: Start with and Video** for a game, or As set in System. Written to `LAUNCH.DAT` at Update SWIRL, one byte per slot. For a game with several discs, set them on disc 1. (GoldenGuy444)
- **Edit window: VMU blocks takes a range.** `10-38` used to turn into 0 without a word, because the box only took a number. It now takes a number or a range, says so when it gets something else, and keeps the top of the range in the META record's spare byte, which openMenu ignores. (Changed in beta 2: the range travels in `LAUNCH.DAT`; that byte is not empty in the community database.)
- **Remove CodeBreaker takes it off the menu disc** at the next Update SWIRL. Until now a disc that already carried it kept it, although the question said otherwise.
- The second logo sheet (`HDRLOGOA.PVR`): the three logos without their white ground, the swirl with its own transparency.
- **Questions people ask**: a short [FAQ](docs/FAQ.md) for anyone new to SWIRL or GDEMU, from questions in the launch thread that went unanswered. 15 new window strings and 10 menu strings in five languages.

### Known limits

- The known limits of [2.17.1](#2171) still apply.
- Not in this release, and why: saves to the serial SD adapter (needs the adapter on the bench), who is online (a release of its own), a light theme (every screen is drawn for a dark ground; it belongs with themes), the selected cover bouncing (it would change how Home looks for everyone; it waits for a setting of its own).

## [2.18.0-preview.1]

Three asks from issue #12: your own Bleem on the menu disc, the red swirl, and a Home that shows only what you played or your favorites. A preview: it goes to the preview channel first.

**Tested on:** Flycast with the 2.18 menu: Header logo Red on a sheet written by this Card Manager, and on a sheet from 2.17 (Red is skipped with a note); Home shows Favorites with two favorites, kept over a restart, and back to all games when the last favorite is removed; with nothing played or no favorites, Home shows all games and says why. The Go suite with the new Bleem check (the file refused when it is not Bleem or too short for the menu to start, on the menu disc after Update SWIRL, kept at the next update, gone after Remove) and the logo sheet check; the host checks with the two Home bits next to the TV refresh bit; the window driven headless through the Bleem panel. Not on a console yet, and no PlayStation disc was started through a real BLEEM.BIN: the launch code is unchanged from 2.17.

**What to test:** (1) Card Manager > Art and info > Bleem: add your BLEEM.BIN, Update SWIRL, then start a PlayStation disc on the Dreamcast; (2) System > Header logo: Red (after Update SWIRL from this Card Manager); (3) System > Home shows: Recently played and Favorites, also with none yet; (4) everything else as in 2.17.1.

### Menu

- **System > Home shows**: Recent, then all games (as before), Recently played (only the ten you played last), or Favorites. Until you have played a game or marked a favorite, Home shows all games and a note says so. Marking or unmarking a favorite on a Favorites Home updates it at once. ([System](docs/USING_SWIRL.md#system))
- **Header logo: Red**, the swirl of the American console, next to Orange and Blue. It needs the logo sheet this Card Manager writes at Update SWIRL; on an older card the row skips Red and says why. "Orange (USA, Japan)" is now just "Orange".
- A PlayStation disc with no Bleem on the menu disc now says where to add it: "No BLEEM.BIN: add Bleem in Card Manager".
- The Home choice lives in two bits of the PRF5 block's fourth byte, next to TV refresh. A 2.17.1 menu keeps them; an older one shows Recent, then all games.

### Card Manager

- **Art and info > Bleem**: pick your own Bleemcast `BLEEM.BIN` once, the way CodeBreaker's `PELICAN.BIN` is picked. SWIRL can't include Bleem. Card Manager refuses a file that is not Bleem or that the menu could not start, keeps yours in the card's SWIRL folder and puts it on the menu disc at every Update SWIRL. **Remove Bleem** takes it off at the next update, also one kept from a GDMENU card. The panel says how many PlayStation discs the card has. ([Card Manager](docs/CARD_MANAGER.md))
- The header logo sheet has a third band, the red logo, and a mark the menu reads to know it is there.
- Adding or removing Bleem counts as a change waiting on the Update SWIRL button. 17 new window strings in five languages.

### Known limits

- The known limits of [2.17.1](#2171) still apply.

## [2.17.1]

Card Manager shows what it is doing while it reads a card, and European consoles get a 50 Hz menu. This release is 2.17.1-preview.2 as it stood on the preview channel for a month with no reports against it, plus this entry; the two preview entries below say what changed and how it was tested. In short: the SD card page shows a progress bar, the folder being read and a log line per folder; a disc that cannot be read in 30 seconds is skipped with a warning instead of holding the whole card; a scan that fails shows its log with **Copy scan report** and **Save scan report**; and on a European Dreamcast with a TV cable, System > TV refresh offers 50 Hz for TVs that show the 60 Hz menu with washed out colour.

**Tested on:** the emulator harness and the Go suite as listed under each preview; the preview channel from 2026-11-05 to 2026-12-05. The TV refresh setting was proven in the emulator set up as a European console, not yet on a PAL console and TV: it is off unless you choose it, and holding B at power on puts the menu back at 60 Hz. Windows is the release; macOS and Linux Card Manager are betas until each has had a run on a real machine.

### Known limits

- At 50 Hz the menu's animations run about a sixth slower, since they count frames; music and the clock are not affected.
- The known limits of [2.17.0](#2170) still apply.

## [2.17.1-preview.2]

Card Manager says what it is doing while it reads a card, and tells on itself when it cannot. A report on r/dreamcast had Card Manager 2.16.1 and the 2.17 preview sitting at "Scanning" on a card that GDMENU Card Manager and Explorer read fine, with no way to see why. Now the SD card page shows a progress bar, the folder being read and a log line per folder with the time it took; a disc that cannot be read in 30 seconds is skipped with a warning naming it instead of holding the whole card; a scan that fails shows its log with **Copy scan report** and **Save scan report**; and the Report a problem page keeps the last scan's log. The scan log is also written to `scan.log` in the app's data folder as it goes, so a scan that never finishes still leaves a trace of the folder it stopped on. Preview 1's TV refresh setting is unchanged.

**Tested on:** the Go suite, including the new checks (a scan's log and report, a folder that never answers is skipped after the limit and the other games come through, a panic while reading a folder comes back as an error with the log, a root that is not a folder); the window driven headless through a 26 game card with one folder that blocks, the skip warning, the failure view with Copy and Save, and the Report a problem page. Not on a card that really stalls: that is what this preview is for.

**What to test (Card Manager):** (1) open a card: the progress panel shows the folders as they are read, then the card as before; (2) **Report a problem** > Card Manager's own scan log shows that scan, **Copy scan report** puts the text on the clipboard, **Save scan report** writes a text file on the Desktop; (3) if a card sits on Reading, what the panel says after 20 seconds, and the report; (4) the menu's TV refresh setting from preview 1, for European consoles on a TV.

### Card Manager

- **Progress while a card is read**: the step it is on, the folder, how many of how many, the time, and a log with one line per folder (name, disc format, milliseconds; slow, cannot read or skipped marked). After 20 seconds with no end the panel says so and offers the report. ([Troubleshooting](docs/TROUBLESHOOTING.md#swirl-card-manager))
- **A folder that cannot be read in time is skipped**, not waited for: after 30 seconds the game is listed with an error, a warning names the folder and the rest of the card opens. The game is still on the card; the next scan tries it again.
- **A scan that fails shows its log**, step by step, with **Copy scan report** and **Save scan report** (a text file on the Desktop). A fault inside the scan that would have taken the program down is caught and reported the same way, naming the folder.
- **Report a problem** has the last scan's log with the same two buttons. The report holds the log, the card's drive (type, file system, size) and the Card Manager version, nothing else. 21 new window strings in five languages.
- `scan.log` in the app's data folder (About > Copy details shows where) is written as the scan goes.

## [2.17.1-preview.1]

TV refresh for European consoles. On a European Dreamcast with a TV cable SWIRL has always run the menu at 60 Hz (PAL60). Some TVs show PAL60 with washed out colour while games at 50 Hz look right (discussion #13, a PAL Dreamcast on composite into a 100 Hz Philips CRT). System > TV refresh now offers 50 Hz. A preview: it goes to the preview channel so the owner who reported it can confirm the fix on his TV before it reaches everyone.

**Tested on:** Flycast set up as a European Dreamcast on a composite cable, with a 60 Hz and a 50 Hz build side by side (the menu draws the same, the trace says "video: 50 Hz (PAL)", no warnings); the Go suite and the host checks, including the save files written by every released layout. Not on a PAL console: Glen's is American, so the row does not even show on it. The colour on a real PAL TV is what this preview is for.

**What to test (European Dreamcast on a TV):** (1) System > TV refresh, set 50 Hz, switch off and on: are the menu's colours right now; (2) the menu at 50 Hz otherwise as before, with thin black bands at the top and bottom; (3) hold B while the Dreamcast starts: the menu comes back at 60 Hz and the row says 60 Hz; (4) a game started from the menu at each setting starts as it did before; (5) a power cycle keeps the setting.

### Menu

- **System > TV refresh**: 60 Hz (as before) or 50 Hz, shown only on a European console with a TV cable. Applies at the next start; the 640 x 480 menu sits inside the PAL frame. Holding **B** at power on goes back to 60 Hz and saves that. ([System](docs/USING_SWIRL.md#system), [Troubleshooting](docs/TROUBLESHOOTING.md#on-the-dreamcast))
- The setting lives in the PRF5 block's fourth byte, reserved until now. A 2.17.0 menu reads the file as before and clears that byte, which puts the menu back at 60 Hz.

### Known limits

- At 50 Hz the menu's animations run about a sixth slower, since they count frames; music and the clock are not affected.

## [2.17.0]

Backdrops, descriptions in your language, and a Card Manager batch. This release is 2.17.0-beta.2 as it stood on the preview channel for three and a half weeks with no reports, plus this entry; the two beta entries below say what changed and how it was tested. In short: eight backdrops behind the menu (Seasonal follows the clock and the month, your own pictures come from Card Manager), game descriptions in German, French, Spanish, Italian and Portuguese that follow System > Language, and in Card Manager: changes waiting on the Update SWIRL button, drag and drop of games, smart collections, Edit selected, box art framing, card names, safe eject, What's new and more keyboard shortcuts.

**Tested on:** Glen's Dreamcast (Retro PSU, GDEMU 5.20.5, VGA, stock Sega VMU and VMU Pro) and his Windows 11 PC on both betas; the emulator harness and the Go suite as listed under each beta; the preview channel from 2026-10-05 to 2026-10-30. Windows is the release; macOS and Linux Card Manager are betas until each has had a run on a real machine.

### Known limits

- The UI and description translations are Claude's and await native speakers; corrections are welcome in `swirl/lang` and `swirl/cardmanager/web/lang`, and any single description can be overwritten in the Edit window.
- A CRT may show shimmer on Horizon's moving lines or Starfield's smallest stars; no report came in during the beta.
- A picture's readability scrim is baked in at the Darken value chosen in Card Manager (less two); lowering Picture dim far below that on the console can make a bright picture harder to read behind the text.
- Eject on a Mac or Linux PC has not had a real machine run.
- Titles outside the 483 title pack have only the description text you type; a Card Manager older than 2.17 drops that text if it rewrites a game's edit.

## [2.17.0-beta.2]

Descriptions in your language, and a Card Manager batch. The menu's game descriptions now follow System > Language, with a translation pack of 483 titles built into Card Manager and your own words per language in the Edit window. Card Manager gains Changes waiting on the Update SWIRL button, drag and drop of games onto the window, smart collections, batch edit, box art framing, card names, safe eject, What's new, more keyboard shortcuts and teaching empty pages. Everything on the card is additive: META.DAT, OPENMENU.INI and the game folders are written exactly as before, so a card from this beta still reads in 2.16 and in other tools.

**Tested on:** Glen's Dreamcast (Retro PSU, GDEMU 5.20.5, VGA) and his Windows 11 PC, through the test list below: everything working. The emulator harness: the 14 screen baseline against beta 1 (identical apart from the clock and the build string), German descriptions from the pack and from an owner's own text with umlauts and ß, the live switch back to English from System > Language, and the W22 path; the Go suite (new tests for the pack, the language files, changes waiting, smart collections, batch edit and the drop flow) and the host checks; the window driven through every new dialog in a headless browser, with the six languages swept. Windows is the release; macOS and Linux Card Manager are betas until each has had a run on a real machine.

**What to test:** (1) Update SWIRL, then System > Language on the console: Deutsch, Français, Español, Italiano, Português, and watch a game's description on Home, in the Library and on the game page follow, and come back to English; (2) in Card Manager, open a game, pick Deutsch in the description box, type your own text, Update SWIRL, and see it on the console; clear it and the built in text returns; (3) the Update SWIRL badge after an edit, a new picture and a new collection, and that it clears after Update SWIRL; (4) drop a game folder, a .cdi and an archive onto the window; (5) a collection with Fill by rule, then add a matching game and Update SWIRL: it should appear in the collection by itself; (6) Edit selected on a few games; (7) Upload image for box art with a tall scan and a wide photo; (8) Card name, then pull the card and put it back: the drive list should show the name; (9) Eject card, then pull the card; (10) a card last written by 2.16: everything as before, the badge silent until the first Update SWIRL.

### Menu

- **Descriptions in the menu's language**: beside the English database the menu loads META_DE.DAT, META_FR.DAT, META_ES.DAT, META_IT.DAT or META_PT.DAT for the language in use (same DAT layout and record as META.DAT, text in UTF-8) and shows a game's translated description on Home, in the Library and on the game page; a game without one shows its English text. Changing the language in System switches at once. A language file that cannot be read gives warning W22 and English. About 180 KB of main memory for a 483 game card, nothing in video memory. ([Descriptions in your language](docs/USING_SWIRL.md#descriptions-in-your-language))

### Card Manager

- **Translation pack**: the 483 community descriptions in German, French, Spanish, Italian and Portuguese, built into the app (no download) and length checked for the 375 byte record. A game is matched by serial, or by its English text when another region's serial carries the same blurb. Written as META_xx.DAT at every Update SWIRL for the games on the card; META.DAT itself is untouched.
- **Edit window, Description**: a language picker on the description box. The built in translation shows greyed out; your own words win and are kept on the card in games.json.
- **Changes waiting**: after every build a note on the card (SWIRL/menu.json) records what the menu was made from. The Update SWIRL button shows how many groups of changes the Dreamcast has not got yet, the card chip says "N changes waiting", and the Games, Art and info, Look and sound and Collections pages carry a "Not on the Dreamcast yet" pill when they hold one. A card last built by an older Card Manager says nothing until its next Update SWIRL. ([SD card](docs/CARD_MANAGER.md#sd-card))
- **Drop games onto the window**: folders, .cdi discs and archives, added through the same pipeline as Add games. The window runs in a browser, which never gives a dropped file's path, so the files are streamed to a staging folder on the PC first; the window says so, and Add games from a folder stays the quicker way for a very large game. The staging folder goes when the job ends, however it ends.
- **Smart collections**: Fill by rule in the collection window: genres, players, online play, accessories, region. The rule's games are added at every build beside the ones you tick, with a live "by rule" preview in the window. The empty Collections page offers three starters. ([Collections](docs/CARD_MANAGER.md#collections))
- **Edit selected**: region, VGA tag, players, online support, genres and accessories for several games at once; everything else about each game stays. ([Games](docs/CARD_MANAGER.md#games))
- **Frame the box art**: a square framing window for uploaded box art (drag, zoom, fill or fit with bars matching the picture's edge) instead of a squashed picture.
- **Card name**: kept on the card in SWIRL/card.json, shown in the drive list and at the top of the window.
- **Eject card**: flushes and dismounts the card and asks Windows to eject it; says so when another program holds it. On a Mac or Linux PC it unmounts.
- **What's new** after an update, and from About.
- **Keyboard**: Ctrl+U for Update SWIRL, Ctrl+1 to 9 for the sections, Esc clears Find a game.
- Empty Collections, Backups and Backdrop pictures pages explain what goes there.
- The window's new strings are in all six languages.
- Credits in the README and About now name the contributors whose pull requests shaped the app: jkoehler11 (the Linux port, #11) and sergiosaint (the Classic styles' padded strings helper, #10).

### Known limits

- The description translations, like the UI strings, are Claude's and await native speakers; any single one can be overwritten in the Edit window.
- Titles outside the pack (homebrew, unusual regions) have only the text you type.
- A game edit written by this beta carries a `desc` field that a Card Manager older than 2.17 drops if it rewrites games.json for that game.
- Eject on a Mac or Linux PC has not had a real machine run.

## [2.17.0-beta.1]

Backdrops. Five new animated backdrops behind the menu, Seasonal following the clock and the weather of the month, a Backdrop motion switch, and your own pictures added in Card Manager. Every backdrop is built from the same soft shapes the menu already draws, so none of them costs card space or video memory; a picture is one compressed texture. The design, with the limits each backdrop keeps to so the cover art and the text stay the focus, is in the repo as docs/BACKDROPS_DESIGN.md. A beta: it ran on Glen's Dreamcast and PC through the list below (previews 1 and 2), and goes to the preview channel for a round with the community before 2.17.0.

**Tested on:** Glen's Dreamcast (Retro PSU, GDEMU 5.20.5, VGA, stock Sega VMU and VMU Pro) and his Windows 11 PC on previews 1 and 2. The emulator harness: the 17 screen baseline, each backdrop from a preset VMU, two pictures through the Card Manager flow and Update SWIRL, German and Portuguese System rows, Glen's card data, the 1000 game disc, the GDMENU Classic style, and save files written by the real 2.13.3, 2.14.0, 2.14.2, 2.14.3 and 2.16.1 builds. The window swept in six languages with the new dialog open. Windows is the release; macOS and Linux Card Manager are betas until each has had a run on a real machine.

**What to test:** (1) System > Backdrop, each of the eight built in backdrops on the console, on a CRT if you have one (thin lines and small dots are what flicker on 480i); (2) Backdrop motion Off, then On, on Seasonal and Spiral; (3) Backdrop motion Off with a picture chosen (nothing should change, since nothing moves over a picture); (4) Card Manager, Look and sound, Backdrop pictures: add a bright photo and a dark one, Update SWIRL, pick each under System > Backdrop, change Picture dim, and confirm the text column stays readable; (5) Remove a picture in Card Manager while the console had it selected, Update SWIRL, boot: the Backdrop row should say "(not usable)" and draw Cover colour, with warning W21 in Diagnostics; (6) a card last written by 2.16: settings kept, Picture dim at 4; (7) a power cycle keeps the chosen backdrop, motion switch and picture settings.

### Menu

- **System > Backdrop**: Cover colour, Night, Seasonal, Tide, Spiral, Starfield, Embers, Horizon, then your own pictures by name. ([Backdrops](docs/USING_SWIRL.md#backdrops))
- **Seasonal** now follows the clock (dawn, day, dusk and night tints, a sun or moon crossing the top), rains in April and November, has mist in March and October, and keeps the fireflies for summer nights.
- **Backdrop motion** On, Off: Off holds every backdrop still, Seasonal's particles included.
- **Your pictures**: SWIRL's glow and shading are drawn over the picture so the menu stays readable; **Picture dim** (0 to 10, starting at the value chosen in Card Manager) appears under Backdrop while a picture is chosen. Nothing moves over a picture. A picture that is missing, the wrong size or damaged shows as "(not usable)", Cover colour is drawn, and Diagnostics gets warning W21.
- Preview 1 had a Pulse backdrop (the glow breathing with the music) and a Picture motion row (an animation over a picture). Both are gone: Pulse's rings were full screen translucent quads, up to two dozen a frame, which the PowerVR's fill rate cannot carry, and it was not engaging enough to earn a cheaper version; motion over a picture did not read well. The SWIRL.DAT byte Picture motion used stays reserved at zero.
- SWIRL.DAT grows a PRF5 block after PRF4 (version 5) for the three new settings and a spare byte. A 2.15 or 2.16 menu reads a version 5 file and keeps everything it knows; a version 4 file reads with the new settings at their defaults. tests/host/savefiles has a file written by the real 2.16.1 build.

### Card Manager

- **Look and sound > Backdrop pictures**: up to 8 pictures per card. Drag and zoom in a 4:3 frame with the menu's text and cover regions marked, set Darken, see the result under SWIRL's own glow and shading, and Card Manager darkens the part behind the text by itself when a picture measures too bright there. Stored as 512 x 512 VQ textures (about 66 KB each) with a binary index (BG.DAT: name, dim, size and checksum per picture) under SWIRL/BG, written to the menu disc at Update SWIRL. ([Backdrop pictures](docs/CARD_MANAGER.md#look-and-sound))
- The window's new strings are in all six languages.

### Known limits

- The speed and opacity limits were tuned in the emulator; a CRT may still show shimmer on Horizon's moving lines or Starfield's smallest stars, which is what the test list is for.
- A picture's readability scrim is baked in at the Darken value chosen in Card Manager (less two, as a margin); lowering Picture dim well below that on the console can make a bright picture harder to read behind the text.

## [2.16.1]

Card Manager only; the menu is the 2.16.0 build. Two backup bugs from the audit, both confirmed in the code and both about keeping the one good copy good.

**Tested on:** the Go suite on Linux and Windows (new tests for both fixes, each shown to fail on the 2.16.0 code first) and Glen's Windows 11 PC. Windows is the release; macOS and Linux Card Manager are betas until each has had a run on a real machine.

### Fixed

- **Update my last backup** removed the backup's copy of anything the card would not list (CM-7). If a folder on the card could not be read, the listing left it out, and the update then treated it as deleted and pruned the good copy from the backup. The update now copies what it can, removes nothing when part of the card could not be read, logs each unread entry, and marks the backup incomplete so the backup list says to run it again. A clean listing prunes as before.
- **New card from scratch** from a backup gave the new card the old card's hidden id (CM-8). The id was copied with the rest of the SWIRL folder, so Update my last backup could not tell the two cards apart and would update the wrong backup. The copy leaves the id out; the new card gets its own the first time it is backed up.

## [2.16.0]

Languages. SWIRL's menus and the Card Manager window can be shown in German, French, Spanish, Italian and Portuguese as well as English. Preview 2 is folded in below.

**Tested on:** Glen's Dreamcast (Retro PSU, GDEMU 5.20.5, VGA, stock Sega VMU and VMU Pro) and his Windows 11 PC, running preview 2 through its test list: System > Language and Console setting on the console, About > Language in Card Manager. The emulator harness: the 17 screen baseline in English, the five languages stepped through on the System row, Spanish kept on the VMU across a boot, accented and malformed UTF-8 names, and save files written by the real 2.13.3, 2.14.0, 2.14.2 and 2.14.3 builds. The Card Manager window screenshotted in all six languages in a headless browser with a sweep for English left behind. Windows is the release; macOS and Linux Card Manager are betas until each has had a run on a real machine.

The translations were written by Claude and checked by machine for placeholders and the font range, not yet by native speakers: corrections are welcome in `swirl/lang` (the menu) and `swirl/cardmanager/web/lang` (the window).

### Menu

- **System > Language**: Console setting (follows the Dreamcast's own language), English, Deutsch, Français, Español, Italiano, Português. Menus, messages, hints, the built in collection and genre names and the sort names follow it; game names, your own collections and the Classic styles do not. Saved on the VMU with the other settings. ([Languages](docs/USING_SWIRL.md#languages))
- The fonts now hold every western European letter (Latin-1), and names in OPENMENU.INI are read as UTF-8, so an accented game name draws properly. A character the fonts lack draws as "?".
- Translations ride on the card in LANG.DAT, which Update SWIRL writes. A file made for another SWIRL version is ignored with warning W20 and the menu shows English.
- Long translated values in System clip short of their labels, and the tab row shrinks to fit longer tab names.

### Card Manager

- **Language** in About: Same as the system, English, Deutsch, Français, Español, Italiano, Português. The whole window follows it. The build log, the card warnings, the health check lines, the app's error messages and the decoded Dreamcast report stay in English, since they go into bug reports. ([Language](docs/CARD_MANAGER.md#language))
- Update SWIRL puts LANG.DAT on the menu disc. A translation whose format differs from the English is left out and named in the build log.

### For translators

- Menu: `swirl/lang/<code>.json`, one file per language, with `en.json` as the reference. `swirl/tools/lang_table.py check` verifies a file.
- Card Manager window: `swirl/cardmanager/web/lang/<code>.json`, English string to translation, with `keys.json` as the list of every string. `swirl/tools/cm_lang.py check` verifies a file.

### Known limits

- A Dreamcast set to Japanese shows English under Console setting; pick a language by hand if you want one.
- The Classic list, Classic grid and GDMENU styles are openMenu's and stay in English.
- Card Manager's build log, card warnings, health check lines, error messages and the decoded Dreamcast report stay in English, since they go into bug reports.
- The translations have not had a native speaker's pass yet.

## [2.15.0]

The release I promised on Reddit: the European logo, card order with dividers, several music tracks, bigger libraries, and the launch defaults people asked for. On the way it found and fixed the way a VMU Pro or VM2 lost favourites and settings after an in game reset. Previews 1 and 2 are folded in below.

**Tested on:** Glen's Dreamcast (Retro PSU, GDEMU 5.20.5, VGA) with a stock Sega VMU and a VMU Pro: launches, in game reset from Crazy Taxi and AeroWings with the VMU Pro on its `SWIRL` card each time, the header logo choices, Start games with, Card order, music tracks, VMU save copy. The emulator harness: the 17 screen baseline, 1100 games, dividers, three music tracks, a silent card, a card that attaches late, a card that hands back wrong bytes, a damaged file, and save files written by the real 2.13.3, 2.14.0, 2.14.2 and 2.14.3 builds. Windows is the release; macOS and Linux Card Manager are betas until each has had a run on a real machine.

### Menu

- **The header logo follows the console's region, or your choice.** A European Dreamcast shows the blue Sega Dreamcast logo, an American or Japanese one the orange logo, both cut from openMenu's own theme picture by Card Manager. System > Header logo: By region, Orange (USA, Japan) or Blue (Europe). The menu reads the logo from a 32 KB file instead of the 512 KB theme picture, so the console starts about a second sooner. A card written by an older Card Manager keeps the orange logo, and the row says so
- **Card order.** A fifth sort in the Library (press X): the games in the order they sit on the card, by GDMENU slot number
- **Dividers become sections.** A GDMENU card divider (a slot named like `*****USA*****` or `--- Arcade ---`, the same marks on both sides) is no longer listed as a game. Each becomes a section in Collections, named after the divider's label, holding the games that follow it on the card up to the next divider, in card order. A bare line of marks makes a section called Section. Games keep their GDEMU slots
- The library holds up to 4096 games (was 1024). Measured on the emulator with 1100 games: 10.5 MB of main RAM free, the same as at 1000
- **Several music tracks.** The menu plays the tracks Card Manager put on the card in order, without a gap, and starts a session on a track picked from the clock. One track plays as before
- **Start games with and Video for every game.** Two System rows set what a game starts with (animation and SEGA screen, animation only, SEGA screen only, straight to the game) and whether VGA is forced, for every game without launch options of its own. A game's own options still win, and Reset to defaults on a game means "follow the System choice"
- **VM2 and VMU Pro: SWIRL keeps a card of its own, so an in game reset no longer loses favourites and settings.** These devices switch to a game's card when the game starts (Game ID) and stayed on it after an in game reset, so SWIRL came back to a card that had never held its files, found nothing, and wrote fresh ones there; every game reset out of collected a copy while the real settings sat on the default card. SWIRL now asks the device for a card named `SWIRL` at start and whenever the device appears after a reset, waits for it to switch, and reads its files there. The first boot carries the files from the card the device was on. The stray copies on game cards are harmless. Game ID off in System keeps everything on the default card
- **Settings no longer lost when a memory card is slow to answer.** A card that does not list its files counts as not answering: nothing is written anywhere, the save says "VMU busy, retrying", and the card is read again. Every write lists the card's directory first; a copy that reads differently twice is treated as not answering, not damaged; a file found damaged is replaced only when it reads so again five seconds later, beside it rather than over it; a file read in late is merged setting by setting with what changed in the meantime
- **VMU saves can copy a save to another memory card** (press Y). The way to take SWIRL's own `SWIRL.DAT` and `OPENMENU.CFG` to a new VMU, since a card that never had them starts with the defaults. Copy protected saves are refused, a VMU game stays a VMU game, and the copy is read back before it is called done
- **About SWIRL** shows the full version and build id
- The save file gains a small block after the play history for the new settings (layout version 4). The history stays where every earlier SWIRL reads it, so going back to 2.14.3 or 2.13 keeps favourites and history. Checked against files written by the real 2.13.3, 2.14.0, 2.14.2 and 2.14.3 builds, in the repository's checks
- The memory check at each stage traces the three memory pools; the launch traces its options
- The Classic styles' padded info lines are written by one bounded helper (sergiosaint's pull request #10)

### Card Manager

- Update SWIRL writes the logo file (`HDRLOGO.PVR`) into the menu disc
- Menu music takes up to nine tracks on the Look and sound page: Use my own music, then Add another track; each track has its own Remove. Tracks go onto the menu disc as `BGM.ADP`, `BGM2.ADP` and so on
- The rebuild log says how long each stage took
- Card health warns when a card holds more games than the menu lists
- Card Manager answers only requests addressed to its own window (`127.0.0.1` or `localhost` on its port); a web page that pointed its own name at this computer could otherwise have used the card operations (audit item CM-20)
- An update download is refused when a byte could not be written, the file could not be closed, or fewer bytes arrived than the release lists (CM-21)
- New card warns when the chosen disk is bigger than any SD card GDEMU takes (over 512 GB) or its model name has nothing of a card reader in it (CM-22)
- Built with Go 1.25 on the release and CI runners; the module asks for Go 1.24 or newer (CM-23)
- A copy onto the card closes its file on every way out, so a failure in the middle of an add on Windows cannot leave the folder locked

### Known limits

- In game reset returns to the game's own start menu in games that trap the button combination themselves (18 Wheeler, AeroWings, Hydro Thunder); Crazy Taxi comes back to SWIRL
- The VGA patch catalog still holds one entry; more arrive once the patch files are in hand
- The card switching devices were tested with a VMU Pro; a VM2 should behave the same (it takes the same command) but has not been run here
- macOS and Linux Card Manager are betas

## [2.14.3]

A correction. 2.14.2's release note said that 2.14.0 and 2.14.1 lost favourites and play history for people upgrading from 2.13. That was wrong: the bug was never there. A SWIRL.DAT written by the real 2.13.3 build loads in the real 2.14.0 build with its favourites intact; the report came from a misread of the file layout, checked against test files made from that same misread instead of from a real build. Nobody lost anything, and 2.14.2's repair could not act on a real file. Sorry for the alarm.

**Tested on:** the emulator harness with a save file written by the 2.13.3 build, read by the 2.14.0, 2.14.2 and 2.14.3 builds (favourites intact each time). The same files are now part of the repository's checks.

### Changed

- The repair and warning W20 from 2.14.2 are removed. The save file keeps the version number 2.14.2 gave it (the bytes are the same as 2.13's; the file now says which version wrote it)
- The save file layout lives in one file that builds on a PC, with checks that read a file written by every released version, so a claim about the upgrade path is tested against real files before anything is built on it

## [2.14.2]

A hotfix that turned out to fix nothing (see 2.14.3). It is safe: the repair it added only acts on a file whose entries match none of the card's games, which a real file never is, and the version number it gives the save file is kept.

**Tested on:** the emulator harness. Not run on a console.

### Changed

- The save file is stamped version 3 (same bytes as before)
- Removed in 2.14.3: a "repair" for a byte shift in 2.13 save files that never existed, and warning W20

### Not in this release

- Everything on the 2.15 preview branch (About shows the build id, the memory pools trace, region logos)

## [2.14.1]

Card Manager only; the menu is the 2.14.0 build. Linux joins macOS as a beta of the app, and two things the 2.14.0 release run turned up are fixed.

**Tested on:** the Linux app and AppImage against a card on Ubuntu 24.04 (install SWIRL over openMenu, add, reorder and remove games, backup, update check, desktop install, the format safety rules), and the menu disc it built booted in the emulator. The port's own author formatted and filled a real 128 GB card on Arch Linux. The Mac app is built and checked by the automated tests on a Mac; it has still not had a full run on a real Mac, which is why it stays a beta.

### Linux (beta)

- SWIRL Card Manager runs on x86-64 Linux, as a static binary or an AppImage, with every feature of the Windows app: cards found through the desktop's mounts, New card from scratch (root through PolicyKit or sudo, confirmed by typing CONFIRM, refusing the disk that holds Linux and anything not removable), Install on this PC under `~/.local/share` with an application menu entry, self update, Preview and VMU capture through the patched Flycast. Written and tested on real hardware by jkoehler11 (pull request #11)
- The filesystem root can never be scanned as a card, so Add games cannot write game folders onto the system disk
- In the game picker, clicking a game's row ticks it; plain folders still open

### Fixed

- **Windows:** right after Card Manager writes the new menu disc, the antivirus or the search indexer often holds a file in it open for a moment, and the swap into folder 01 (or the cleanup of an unfinished copy) failed with "Access is denied". Renames and deletes on the card now try again for up to four seconds. Seen on GitHub's Windows runner, which runs Defender, in two tests that pass on a quiet PC
- Update SWIRL keeps the old menu's IP.BIN; its boot file name is now always 1ST_READ.BIN, so a damaged name in the old menu cannot produce a menu the BIOS will not start

### Known limits

- Everything under 2.14.0's **Known limits** still applies
- **Linux:** formatting was proven on one distribution (Arch) and one reader; udisks mounts the fresh card under `/media/<user>` or `/run/media/<user>`, and if it does not appear, unplug and replug the card and use Install SWIRL. Only x86-64 builds are published; arm64 works from source
- **macOS:** unchanged from 2.14.0 and still a beta

## [2.14.0]

The hardening release. Everything from previews 1 to 4 (VM2 and VMU Pro game cards, the animated VMU screen, the full boot sequence, bounded GDEMU waits) plus what was planned for 2.14.1, in one stable version. The audit behind it, the fix plan and the test harness are in the repo's history; what matters is below.

**Tested on:** a Dreamcast with a Retro PSU, GDEMU firmware 5.20.5, a stock Sega VMU, a VGA cable to a monitor, and a 64 GB card that came from the openMenu Virtual Folder Bundle with 52 discs. Everything else in the lists below was proven in the emulator harness and in the automated suites, not on a console. See **Known limits** at the end of this entry for what that means.

### Game launches (previews 3 and 4)

- Games start with the boot animation and the SEGA screen, as they do from openMenu and GDMENU. **Start with** in a game's launch options still skips them per game, and options you already set are kept
- SWIRL never waits for ever on a GDEMU that does not answer. Every wait for the drive has a limit; if the image change is not answered or the game's disc does not become ready, SWIRL switches back to the menu disc and says why instead of leaving a blank screen
- The drive is locked while SWIRL talks to the GDEMU, so the system's own drive status poll cannot interrupt a command half way
- Games start about seven seconds sooner. The save before a launch used to draw a second frame inside the frame being drawn, which left the menu drawing into a closed list for seconds (that was the black screen between **Starting** and the game since 2.13)

### VM2, VMU Pro and the animated VMU (previews 1 and 2)

- When a game starts, SWIRL tells a VM2, VMU Pro, USB4MAPLE or Pico2Maple which game it is (the Game ID), so it switches to that game's own memory card, as the openMenu Virtual Folder Bundle does. **System > VM2 / VMU Pro game cards** turns it off. A standard VMU is never sent anything new; a device that is busy or silent cannot hold up a game (about a second in total)
- The VMU screen animates: a power on intro, a glint on the System tab, your own logo spiralling in, a countdown and progress while saving, a tick or a cross with the reason
- A memory overflow in the picture loader (32 bytes past a buffer at every start up, latent since the header logo) is fixed; it could stop the Dreamcast at a launch

### Games with no VGA mode

- A few games (Hydro Thunder is one) have no VGA output of their own: over a VGA cable they reach the SEGA screen and then the display shows nothing. Card Manager now carries community VGA patches for such games and applies them in place on the card, a few bytes, with an undo. The Games tab shows **Needs patch**, **Patched**, or **No (patch removed)**, and **Edit** has **Apply VGA patch** and **Remove VGA patch** with the patch author
- The first time a card holds a game that needs a patch, the SD card page asks how your Dreamcast is connected. **VGA cable**: those games are patched at once, and any game you add later that needs one is patched when it is found. **TV**: nothing is patched. Change the answer under **About**. A patch you removed by hand stays off
- First patch in the catalog: Hydro Thunder v1.020 (USA) by TapamN. You can add your own: a `catalog.json` and `.dcp` files in Card Manager's `patches` folder

### Card Manager: going back is always possible

- The menu that was on the card before SWIRL (openMenu, GDMENU, the Virtual Folder Bundle) is kept as `01_original_...` and never pruned. Backups lists it first with **Go back to openMenu**
- Whatever is in folder 01 is recognised: a GDI or CDI menu, a game, an unknown image. A game in 01 blocks the install with a message instead of being moved
- Every menu backup has a manifest (which menu, when, why, which games were in which slot). A backup with a missing or short file is not restored; one whose games no longer match the card asks first
- An art or info file (BOX, ICON, META, VMU, SHOT.DAT) that Card Manager cannot read is kept and reported, never replaced with an empty one; the scan checks DAT versions
- Coming from the Virtual Folder Bundle: `DISCDB.JSON` is kept in step with the folders when games are added, removed or renumbered (Glen's own card had folder 17 as Hydro Thunder while the database said Dino Crisis); virtual folders become collections once; `type.txt` and `disc.txt` are carried; a database that cannot be read is set aside with a note
- The same corrected Sega serials as the menu, from one table (`serials.tsv`)
- Folder numbers up to 9999, and **Close the gaps** in the health check for the numbering gaps GDEMU stops at (done through the journal, so a failure undoes itself)
- Taking over from openMenu or GDMENU keeps what their list knew: names, regions, VGA and dates that differ from the disc become SWIRL edits, unknown keys are carried and written back, `BLEEM.BIN` comes along from a GDMENU disc

### Card Manager: safer writes

- One lock per card: two operations can no longer run into each other
- The cover grid closes the menu disc before any write, so a Windows rename can no longer fail half way (the cause of a card left without a menu)
- Replacing the menu is two folder renames with a staged copy; a restore copies the backup instead of moving it
- Renumbering is journaled and undone on failure; added games are copied as `NN.part` and renamed when complete; every card write is flushed to the card

### Menu: memory safety in the inherited code

- A bad line, a five digit or stray slot, or an under reported count in OPENMENU.INI is skipped and reported instead of crashing, hanging the boot or dropping every game after it
- A picture that does not fit its slot or has a bad header shows the missing picture instead of corrupting video memory; theme files are checked by size and header, not only by name
- The Classic styles no longer freeze on a long unbroken description, and custom themes on the card are listed and load
- A DAT file with a bad header or table is refused or trimmed instead of read past its end; a damaged OPENMENU.CFG is reported, never copied from an unset pointer
- A multi disc set with more than six entries no longer shifts the slot table in the Classic list

### Menu: saves, memory cards and launches

- Two copies of SWIRL.DAT on the VMU: a save writes the new copy, checks it, then retires the old one, so a card pulled mid write never loses your library. Older SWIRL builds read the file unchanged
- A full VMU says **No space on VMU. Free N blocks** instead of "check the VMU", and System no longer says "retrying" when nothing retries
- A memory card that answers after start up (a VM2 switching cards, a slow VMU) is read within eight seconds instead of ignored until the next power on
- OPENMENU.CFG stays openMenu's version 1 on the VMU, so stock openMenu and the Virtual Folder Bundle keep reading your settings when you switch back; the "SWIRL took over once" flag lives in SWIRL.DAT
- A game marked `type=other` (an audio CD, a demo disc) goes to the console's own menu
- A launch that would write over the loader's memory stops with a message instead of corrupting it; CodeBreaker, Bleem and cheat files are checked for size before loading
- A disc change under a read no longer freezes the menu; the sort choice and an older SWIRL.DAT are saved on their own
- Games start about seven seconds sooner. The save before a launch used to draw a second frame inside the frame being drawn, which left the menu drawing into a closed list for seconds (that was the black screen between **Starting** and the game). On a console without a serial cable the warnings this produced went out at 57600 baud, so with the new hang watchdog a launch ended in a hang report instead of a game. Found by the first report photographed off a real console

### Report a problem

- SWIRL now keeps a log of what it does from power on and counts anything that goes wrong: a save that failed, a picture it could not use, a launch that came back, a line in OPENMENU.INI it could not read. **System, Diagnostics** on the Dreamcast lists them in plain words, and **A** there shows the whole log as QR codes. After a crash or a hang the codes are on the screen already; hold **X** while the console turns on for the start up log
- Card Manager has a new **Report a problem** page. Scan the codes with your phone and paste the text, in any order, or drop photos of the screen on the page. It shows the report in plain words: what happened, the console and what was plugged in, each warning and what it means, where a crash stopped, and the steps SWIRL took. **Copy for GitHub** puts a ready to paste issue on the clipboard with the raw report attached. Nothing is sent anywhere by itself
- The **Report a problem** button on the preview bar opens this page, and About explains the console side under **Diagnostics**

### Card Manager, smaller things

- Games are counted the way SWIRL counts them: a multi disc game is one game, so a card with 52 discs and six extra discs says **46 games on 52 discs**
- A different build of the same version replaces the copy already running instead of opening a window onto it
- An entry with an empty ID is never carried into a rebuilt art or info file; the menu names the entry it dropped and why

### Known limits and open questions

Read this before you report a problem; it may already be here.

- **VM2 and VMU Pro:** the Game ID and the late card handling were built from the devices' documentation and tested with a simulated VM2 in the emulator. Two testers ran preview 1 and 2 on real devices. This stable build has not been run on a VM2 or VMU Pro by me. If yours does not switch cards, or SWIRL does not come up with it plugged in, hold **Y** at power on to start SWIRL with defaults, then use **Report a problem** (below)
- **In game reset (A+B+X+Y+Start):** it brings you back to SWIRL only from games that route the combo through the BIOS (Crazy Taxi, Sonic Adventure and most Sega titles). Games that reset to their own title screen (18 Wheeler, AeroWings, Hydro Thunder and most arcade ports) never call the BIOS, so nothing SWIRL can do catches them. It needs `reset_goto = 1` in GDEMU.INI, which Card Manager sets
- **Games with no VGA mode:** over a VGA cable they reach the SEGA screen and then the display shows nothing. The catalog of patches has one entry (Hydro Thunder v1.020 USA). Other titles from the ConsoleMods VGA patch list will be added as their patches are collected; until then apply them with Universal Dreamcast Patcher, or set **Video: Game default** on the game and play over a TV
- **Multi disc games in the counts:** SWIRL shows a set as one title. Card Manager now says both numbers
- **CDI images cannot be patched in place** (VGA patches); only GDI. Card Manager says so
- **CodeBreaker and Bleem:** the files are checked for size before loading, not by content. A wrong `PELICAN.BIN` of the right size is not detected
- **Clone GDEMU boards and older firmware:** the bounded waits and the return to the menu were tested against a GDEMU 5.20.5. A board that answers the image change late may see "GDEMU did not answer" where it used to work; the wait is three seconds. Report it with the QR codes and the board and firmware
- **15 kHz displays in High picture quality:** never tested. Use **System > Picture quality: Standard** on a TV if the picture is unstable
- **Mac:** Card Manager on macOS is still a beta and the Mac build of this version was not run on a card by me
- **Report a problem:** photo decoding needs a sharp photo with the whole code in the frame. If yours does not read, scan the codes with your phone's camera app and paste the text
- Not fixed in this version and tracked for the next: the Card Manager log is not attached to a report automatically; a restored old menu's list is not rebuilt from the current folders (Restore refuses on a mismatch and offers to restore anyway); `._` files left by macOS are not cleaned up on Windows

## [2.14.0-preview.3]

**This is a preview for testing.** Card Manager offers it to anyone who chose **Try the preview**.

### Game launches

- Games now start with the boot animation and the SEGA screen, as they do from openMenu and GDMENU. SWIRL used to skip both by default, which is not how any game was tested by its makers. **Start with** in a game's launch options still lets you skip them per game, and options you already set are kept
- SWIRL no longer waits for ever on a GDEMU that does not answer. Every wait for the drive has a limit; if the image change is not answered or the game's disc does not become ready, SWIRL switches back to the menu disc and tells you why instead of leaving a blank screen
- The drive is locked while SWIRL talks to the GDEMU, so the system's own drive status poll can no longer interrupt a command half way

### What to test

- Start a few games. Do they all reach the game, with the animation and SEGA screen first?
- A game that shows the SEGA screen and then gives your display **no signal** is running in a video mode your display can't show, not a launch problem. Hydro Thunder is the known case: its original release has no VGA mode, and the All Stars re release outputs an unstable VGA picture that many monitors and scalers refuse. Try **Video: Game default** in its launch options, or a TV connection
- In a game's launch options, set **Start with: Straight to the game** and start it: it should skip the animation and SEGA screen as before

## [2.14.0-preview.2]

**This is a preview for testing.** Card Manager offers it to anyone who chose **Try the preview**.

### Animated VMU screen

- **Power on:** the SWIRL logo on the VMU breaks apart, spins into a three armed galaxy that collapses into the centre, and the swirl paints itself back like a brush stroke. The word types in and the screen flashes twice. It plays while SWIRL loads, and only after the settings have been read, so start up is unchanged
- **System tab:** the logo plays its intro, then a glint of light runs along the swirl every few seconds with sparkles around it
- **Your own logo (LOGO.VMU from Card Manager):** it spirals in from the centre, flashes, and a shine sweeps across it every few seconds
- **Saving:** the VMU follows the banner. A 3, 2, 1 countdown with a draining ring; a "saving" picture while the card is written; bits flowing into a little VMU during "Saving... please wait"; then a tick that draws itself with "SAVED". A failed save shows a shaking cross with the reason (NO SPACE, VMU BUSY, CHECK VMU)
- Nothing is sent to the VMU while a save is writing, and the VMU is left alone once a game starts
- The VMU is drawn on its own thread, so the menu never waits for it

### Fixes

- Fixed a memory overflow when loading full size pictures (the header logo and the Classic style backgrounds): 32 bytes were written past the end of a buffer at every start up. It could make a game launch stop with an error report
- If SWIRL ever stops with an error, the report is now shown as QR codes that take turns every few seconds. Photograph each one for a bug report

### What to test

- Power on a few times with a VMU in: does the intro play, and does SWIRL start as before?
- Change a setting and watch the VMU through the countdown, saving and saved
- VM2 or VMU Pro owners: does the screen animate on your device too?

## [2.14.0-preview.1]

**This is a preview for testing.** It is offered in SWIRL Card Manager 2.13.3 or newer as **Try the preview**.

### VM2 and VMU Pro game cards

- When a game starts, SWIRL tells a VM2, VMU Pro, USB4MAPLE or Pico2Maple which game it is (the Game ID), so it switches to that game's own memory card, as the openMenu Virtual Folder Bundle does
- It is only sent when a game starts, after SWIRL has saved, and only to those devices. A standard VMU is never sent anything new. It works from SWIRL and from the Classic styles, and for CodeBreaker and Bleem launches too
- New setting: **System > VM2 / VMU Pro game cards** (on by default). Turn it off to keep one card for everything
- A device that is busy or doesn't answer can't hold up a game: SWIRL waits at most about a second in total, then starts the game anyway

### What to test

- **VM2 or VMU Pro owners:** start a few games. Does your device switch to each game's own card, and do the games save and load there?
- Turn the setting off, start a game: does the device stay on its current card?
- Go back to SWIRL from a game with the in game reset (A+B+X+Y+Start). Are your SWIRL settings and favourites still there, or does SWIRL start with default settings? Please tell us either way
- **Standard VMU owners:** everything should work exactly as in 2.13.2

## [2.13.4]

### Fixes

- Fixed a memory overflow when SWIRL loads full size pictures (the Sega Dreamcast header logo, and the backgrounds of the Classic styles): 32 bytes were written past the end of a buffer at every start up. It could corrupt SWIRL's memory and make the Dreamcast stop later, for example when starting a game

## [2.13.3]

Card Manager only. The menu on your card stays 2.13.2.

### Previews

- Card Manager can now offer **previews** of the next version for testing. A green bar says when one is up, with **See what's new**, **Try the preview** and **Not now** (hides it until the next preview)
- A preview is never installed unless you click **Try the preview**; **Update now** and the daily check only install released versions
- While you use a preview, a bar says so and links to **Report a problem**. **About > Back to the released version** puts the released version back
- **About > Tell me about preview versions** (on by default) turns the offers off

## [2.13.2]

### Fixes

- SWIRL no longer stops on a black screen when a memory card doesn't answer at power on (a VM2 or VMU Pro switching cards, or a faulty VMU). It waits up to 1.5 seconds, then starts; the card is picked up when it answers
- Settings and favorites are kept when a memory card is busy or slow: a failed save is tried again after a few seconds, every save is read back to check it, and the result shows in System > Save settings to VMU
- If SWIRL started before the memory card was ready, it reads the card's save and merges it before writing, instead of replacing it with default settings
- Saves always finish before SWIRL starts a game, changes style or opens the BIOS: the screen shows "Saving... please wait" and keeps moving meanwhile. Only one part of SWIRL uses the memory card at a time. A card that stops answering still ends the save with an error instead of holding the Dreamcast
- "VMU beep on save" is now saved like the other settings (it was lost at power off unless a game was started)
- A damaged SWIRL save file is replaced at the next save instead of being ignored
- Holding Y at power on to go back to the SWIRL style now sticks: the style is saved to the VMU straight away. Before, the Classic style came back at the next power on unless a game was started
- Holding Y at power on is read several times, and holding it for about a second after a Classic style appears also switches back to SWIRL. A Y held from power on is never passed on to a Classic style (where Y leaves to the BIOS, which could then stop on the Dreamcast logo)
- Start up is recorded step by step. If SWIRL ever stops with an error, it now shows a report screen to photograph instead of restarting the Dreamcast over and over

### Start up

- SWIRL appears sooner at power on: the save file is read once instead of twice (about half a second), and the fade in starts after at most 1 second (was 2.5) and takes 0.45 seconds (was 0.7). The sound start is unchanged, so no pops

### Saving

- A banner shows where every change is: "Unsaved changes. Saving in 3", then "Saving... please wait" (kept up 2 seconds after the save is done), then "Saved to VMU" or why it couldn't save. It shows on every screen, so favourites and launch options are covered too
- Menu style: picking a style now says "Press A to switch to ... It saves right away." Pressing A saves at once, shows the result, then switches. A style picked but not switched to is dropped when you leave the row
- No VMU, or no space: the banner says so once instead of trying again
- Switching style from a Classic style's settings (Save or Apply) no longer starts the first game in SWIRL: the button that made the switch is ignored until it is let go
- A style change made with Apply in the Classic settings is now saved too, like SWIRL's own Menu style, so the old style doesn't come back at the next power on

### CodeBreaker

- "Play with CodeBreaker cheats" is always listed in a game's launch options; without CodeBreaker on the card it is greyed out and says how to add it
- SWIRL Card Manager: Art and info > CodeBreaker adds your own PELICAN.BIN (and a CHEATS folder or FCDCHEATS.BIN next to it) to the menu disc
- Cheats for games whose serial has a dash (for example T-8101N) are found

### SWIRL Card Manager

- VMU screens from the games moved from Look and sound to Art and info, next to the new CodeBreaker panel

## [2.13.1]

### Fixes

- Choosing Classic list, Classic grid or GDMENU no longer freezes the Dreamcast on cards set up from GDMENU or from scratch. Update SWIRL now adds the openMenu theme files and fonts those styles need (from openMenu's official release, checked by its SHA-256; files already on the card are kept)
- A card whose Classic style can't run starts in SWIRL instead of freezing, so cards affected by this start again after the update. The Style setting shows "needs Update SWIRL" until the files are there
- Hold Y while the Dreamcast starts to go back to the SWIRL style from any style

## [2.13.0]

### SWIRL Card Manager for macOS (beta)

- The Mac version is a beta. Please report anything that does not work, and pick "SWIRL Card Manager on a Mac (beta)" in the bug report
- SWIRL Card Manager now runs on Macs (macOS 10.15 or newer, Apple Silicon and Intel) with every feature of the Windows app: adding games and archives, names, art, screenshots, collections, music, backups, the health check, New card from scratch, Preview in Flycast and VMU screen capture
- Download the .dmg and drag the app to Applications, or use Move to Applications from inside the app; it updates itself like the Windows version
- Formatting uses the same FAT32 writer as on Windows, asks for your Mac password, and refuses the startup disk, internal drives and disk images; you confirm by typing the card's name
- A card is only called write protected when macOS reports its lock switch is on. When macOS does not let the app write to the card directly, it formats it with macOS Disk Utility instead
- The app window uses Chrome, Edge or Brave in app mode when one is installed, otherwise Safari
- Spotlight is kept from indexing cards formatted by the app, so macOS does not write its index onto them
- The hidden "._" files macOS writes next to every file on a FAT32 card are removed from the card, and are never mistaken for a disc (they made a freshly updated card show "No menu yet")
- The patched Flycast used for Preview and VMU capture is built for the Mac by the release workflow; its source changes are in swirl/vmucap

### Fixes (Windows and Mac)

- Art from the game discs no longer shows an error when there is nothing to add; it now says every game already has art
- Hidden "._" files copied from a Mac are never mistaken for a disc
- Version tags are left out of game names: a game added as "Toy Commander v1.022" is named "Toy Commander" even when its serial is not in the Redump list, and Tidy names offers the same for games already on the card

### SWIRL menu

- Version 2.13 to match; no changes on the Dreamcast.

## [2.12.1]

### SWIRL Card Manager

- A Buy me a coffee link in the About window, for anyone who wants to say thanks. SWIRL stays free.

## [2.12.0]

### SWIRL menu

- The Sega Dreamcast logo is back at the top left of every screen, on every card. It is taken from openMenu's USA theme picture on the menu disc, and SWIRL now finds it even when the disc has no `EMPTY.PVR`.

### SWIRL Card Manager

- Update SWIRL adds openMenu's USA theme picture (the source of the header logo) to menu discs that do not have it, such as new cards. It is downloaded once from openMenu's own GitHub release, checked against a fixed checksum and kept with the app's data. Without an internet connection SWIRL shows its name in the header instead, as before.

## [2.11.0]

First public release.

### SWIRL menu

- Home, Library, Collections and System tabs with a 24 bit, anti aliased renderer and 8 bit alpha fonts
- Box art that loads sharp, with cross fades and prefetching, and a cover coloured backdrop
- Collections: favorites, recently and most played, party games, online, light gun, every genre, VGA, imports, homebrew, and your own collections
- Game page with description, two screenshots, VMU preview, play stats and a disc picker for multi disc games
- Per game launch options: region, video (Force VGA or game default), boot animation and SEGA screen, CodeBreaker
- Region free and VGA by default for every game
- Menu music with a built in theme (SWIRL Main Theme), navigation sounds, adjustable volumes, and pop free sound chip handling
- Smooth fade in from the boot screen once art and music are ready
- Five animated screen savers (cover drift, game showcase, swirl, bouncing logo, dim the screen), 1 to 30 minutes, with a preview
- Accent colours, night and seasonal backdrops, 12 or 24 hour clock, rumble, VMU beep, start on Home or the last played game
- VMU logo and game text on the VMU, VMU save manager, controller test, exit to BIOS
- The classic openMenu list, grid and GDMENU styles are still available
- Built with GCC 15.1 and KallistiOS 2.2.1

### SWIRL Card Manager

- The SWIRL logo in the app header, the About window, the app icon and shortcuts, and on the VMU
- One Windows exe that can install itself (Start menu, desktop shortcut, Settings > Apps uninstall) and opens in its own window
- Checks GitHub for new versions and updates itself, verifying the SHA-256 checksum
- New card from scratch: FAT32 format with GDEMU friendly settings, pick games one by one or copy a folder
- Add games from folders, disc images and .zip, .7z and .rar archives (including solid and multi part), unpacked straight onto the card
- Duplicate detection by serial and disc number, proper names from the Redump list, multi disc grouping
- List and cover grid views, drag to reorder, Edit window for names, art, VMU screens, screenshots and details
- openMenu art and info databases, art from the discs, screenshots from libretro thumbnails, VMU screen capture in an emulator
- Your own menu music and VMU logo, collections, GDEMU.INI settings, card health check and Flycast preview
- Full card backups to your PC with incremental updates and cancel, restore through New card from scratch
- Old menus and removed games kept in SWIRL_BACKUP with restore
- About window (F1) with shortcuts, credits and copyable details; F5 and Ctrl+F shortcuts

[2.13.0]: https://github.com/TheGlengineer/SWIRL/releases/tag/v2.13.0
[2.12.1]: https://github.com/TheGlengineer/SWIRL/releases/tag/v2.12.1
[2.12.0]: https://github.com/TheGlengineer/SWIRL/releases/tag/v2.12.0
[2.11.0]: https://github.com/TheGlengineer/SWIRL/releases/tag/v2.11.0
