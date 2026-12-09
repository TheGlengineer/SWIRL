package main

import (
	"bytes"
	"os"
	"path/filepath"
	"testing"
)

// The Start with and Video chosen in the Edit window travel to the console in LAUNCH.DAT: one byte per slot
// in the layout the menu reads, only for the game the edit was made against, and the file goes away again
// when the last choice does.
func TestLaunchDat(t *testing.T) {
	t.Setenv("LOCALAPPDATA", t.TempDir())
	t.Setenv("XDG_CACHE_HOME", os.Getenv("LOCALAPPDATA"))
	t.Setenv("HOME", os.Getenv("LOCALAPPDATA"))
	logf := func(string, ...any) {}

	// the byte for each choice, as ui/swirl/sw_lib.c reads it
	for _, c := range []struct {
		start, video string
		want         byte
	}{
		{"", "", 0},
		{"both", "", 3<<3 | 0x20},
		{"animation", "", 1<<3 | 0x20},
		{"license", "", 2<<3 | 0x20},
		{"none", "", 0x20},
		{"", "vga", 0x40},
		{"", "game", 0x40 | 4},
		{"none", "game", 0x20 | 0x40 | 4},
		{"NONE", " Game ", 0x20 | 0x40 | 4},
		{"sideways", "hdmi", 0}, // not choices the menu knows
	} {
		if got := launchFlags(&GameEdit{Start: c.start, Video: c.video}); got != c.want {
			t.Fatalf("%q %q: %#x, want %#x", c.start, c.video, got, c.want)
		}
	}
	if launchFlags(nil) != 0 {
		t.Fatal("no edit must be no choice")
	}

	card := t.TempDir()
	writeTestCDI(t, filepath.Join(card, "02", "disc.cdi"), "FIRST GAME", "T-00001N")
	writeTestCDI(t, filepath.Join(card, "03", "disc.cdi"), "SECOND GAME", "T-00002N")
	writeTestCDI(t, filepath.Join(card, "04", "disc.cdi"), "THIRD GAME", "T-00003N")
	if err := installSwirl(card, "", false, logf); err != nil {
		t.Fatal(err)
	}
	if _, err := readDiscFile(filepath.Join(card, "01"), "LAUNCH.DAT", 1<<20); err == nil {
		t.Fatal("LAUNCH.DAT on a card with no choices")
	}

	// the Edit window saves a choice for folder 03, and it reads back
	save := func(folder, name, serial, start, video string) {
		t.Helper()
		if err := SaveGame(SaveGameRequest{Root: card, Folder: folder, Name: name, Serial: serial, Region: "JUE", VGA: true, Date: "20000101", Start: start, Video: video}); err != nil {
			t.Fatal(err)
		}
	}
	save("03", "SECOND GAME", "T-00002N", "none", "game")
	det, err := GetGameDetail(card, "03")
	if err != nil || det.Start != "none" || det.Video != "game" {
		t.Fatalf("detail %+v %v", det, err)
	}
	if det, _ := GetGameDetail(card, "02"); det.Start != "" || det.Video != "" {
		t.Fatalf("folder 02 took a choice it was not given: %+v", det)
	}
	c, _ := ScanCard(card)
	before := menuInputs(card, c)["edits"]
	save("04", "THIRD GAME", "T-00003N", "", "vga")
	if menuInputs(card, c)["edits"] == before {
		t.Fatal("a start choice is not a change waiting")
	}

	if err := installSwirl(card, "", false, logf); err != nil {
		t.Fatal(err)
	}
	b, err := readDiscFile(filepath.Join(card, "01"), "LAUNCH.DAT", 1<<20)
	if err != nil {
		t.Fatal("LAUNCH.DAT not on the menu disc: ", err)
	}
	want := []byte{'S', 'W', 'L', 'N', 2, 0, 5, 0, 0, 0, 0, 0x20 | 0x40 | 4, 0x40, 0, 0, 0, 0, 0}
	if !bytes.Equal(b, want) {
		t.Fatalf("LAUNCH.DAT % x, want % x", b, want)
	}

	// an edit left behind by another disc in the same folder is not this game's
	edits := loadEdits(card)
	edits.Games["02"] = &GameEdit{Product: "SOMETHING ELSE", Start: "none"}
	edits.save()
	c, _ = ScanCard(card)
	if b := buildLaunchDat(c, loadEdits(card)); b[8+2] != 0 {
		t.Fatalf("slot 2 took another disc's choice: % x", b)
	}

	// back to "As set in System" on both: the file leaves the disc
	save("03", "SECOND GAME", "T-00002N", "", "")
	save("04", "THIRD GAME", "T-00003N", "", "")
	if err := installSwirl(card, "", false, logf); err != nil {
		t.Fatal(err)
	}
	if _, err := readDiscFile(filepath.Join(card, "01"), "LAUNCH.DAT", 1<<20); err == nil {
		t.Fatal("LAUNCH.DAT stayed on the disc after the last choice was taken back")
	}
}

// A VMU block range ("10-38") is kept in games.json and travels in LAUNCH.DAT. It never touches the META
// record's spare byte, and a value already there is never read as a range: the community database holds
// stray values in that byte, and 2.18.0-beta.1 showed them as ranges nobody had typed.
func TestMetaVMURange(t *testing.T) {
	b := encodeMeta(Meta{Players: 1, VMUBlocks: 10, VMUMax: 38, Description: "x"})
	if b[1] != 10 || b[2] != 0 || b[3] != 0 {
		t.Fatalf("record bytes % x", b[:8])
	}
	for _, stray := range []byte{7, 37, 133, 255} {
		raw := encodeMeta(Meta{VMUBlocks: 5})
		raw[2] = stray
		if m := decodeMeta(raw); m.VMUMax != 0 || m.VMUBlocks != 5 {
			t.Fatalf("a stray spare byte %d became a range: %+v", stray, m)
		}
	}
	for _, c := range []struct {
		m    Meta
		want byte
	}{
		{Meta{VMUBlocks: 10, VMUMax: 38}, 38},
		{Meta{VMUBlocks: 10, VMUMax: 10}, 0},
		{Meta{VMUBlocks: 10, VMUMax: 4}, 0},
		{Meta{VMUBlocks: 0, VMUMax: 20}, 0},
		{Meta{VMUBlocks: 10}, 0},
	} {
		m := c.m
		if got := launchVMUMax(&GameEdit{Meta: &m}); got != c.want {
			t.Fatalf("%+v: top %d, want %d", c.m, got, c.want)
		}
	}
	if launchVMUMax(nil) != 0 || launchVMUMax(&GameEdit{}) != 0 {
		t.Fatal("no edit must be no range")
	}

	// through the Edit window's save and an Update SWIRL: the range is on the disc in LAUNCH.DAT, reads back
	// in the editor, and the game's META record keeps a clean spare byte
	t.Setenv("LOCALAPPDATA", t.TempDir())
	t.Setenv("XDG_CACHE_HOME", os.Getenv("LOCALAPPDATA"))
	t.Setenv("HOME", os.Getenv("LOCALAPPDATA"))
	logf := func(string, ...any) {}
	card := t.TempDir()
	writeTestCDI(t, filepath.Join(card, "02", "disc.cdi"), "FIRST GAME", "T-00001N")
	writeTestCDI(t, filepath.Join(card, "03", "disc.cdi"), "SECOND GAME", "T-00002N")
	if err := SaveGame(SaveGameRequest{Root: card, Folder: "03", Name: "SECOND GAME", Serial: "T-00002N", Region: "JUE", VGA: true, Date: "20000101", Meta: Meta{Players: 1, VMUBlocks: 10, VMUMax: 38}}); err != nil {
		t.Fatal(err)
	}
	if err := installSwirl(card, "", false, logf); err != nil {
		t.Fatal(err)
	}
	ld, err := readDiscFile(filepath.Join(card, "01"), "LAUNCH.DAT", 1<<20)
	if err != nil {
		t.Fatal("LAUNCH.DAT not on the menu disc: ", err)
	}
	want := []byte{'S', 'W', 'L', 'N', 2, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 38}
	if !bytes.Equal(ld, want) {
		t.Fatalf("LAUNCH.DAT % x, want % x", ld, want)
	}
	det, err := GetGameDetail(card, "03")
	if err != nil || det.Meta.VMUBlocks != 10 || det.Meta.VMUMax != 38 {
		t.Fatalf("the editor lost the range: %+v %v", det.Meta, err)
	}
	if det, _ := GetGameDetail(card, "02"); det.Meta.VMUMax != 0 {
		t.Fatalf("folder 02 took a range it was not given: %+v", det.Meta)
	}
}
