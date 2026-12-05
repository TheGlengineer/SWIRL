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
	want := []byte{'S', 'W', 'L', 'N', 1, 0, 5, 0, 0, 0, 0, 0x20 | 0x40 | 4, 0x40}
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

// A VMU block range ("10-38") lives in the META record's spare byte and survives a write and a read; a top
// that is not above the bottom is no range.
func TestMetaVMURange(t *testing.T) {
	m := decodeMeta(encodeMeta(Meta{Players: 1, VMUBlocks: 10, VMUMax: 38, Description: "x"}))
	if m.VMUBlocks != 10 || m.VMUMax != 38 {
		t.Fatalf("range lost: %+v", m)
	}
	b := encodeMeta(Meta{VMUBlocks: 10, VMUMax: 38})
	if b[1] != 10 || b[2] != 38 || b[3] != 0 {
		t.Fatalf("record bytes % x", b[:8])
	}
	for _, c := range []Meta{{VMUBlocks: 10, VMUMax: 10}, {VMUBlocks: 10, VMUMax: 4}, {VMUBlocks: 0, VMUMax: 20}, {VMUBlocks: 10}} {
		if b := encodeMeta(c); b[2] != 0 || decodeMeta(b).VMUMax != 0 {
			t.Fatalf("%+v kept a range: % x", c, b[:4])
		}
	}
	// a record from another tool with a stray value in the spare byte below the block count shows no range
	raw := encodeMeta(Meta{VMUBlocks: 20})
	raw[2] = 7
	if decodeMeta(raw).VMUMax != 0 {
		t.Fatal("a stray spare byte became a range")
	}
}
