package main

import (
	"bytes"
	"math/rand"
	"os"
	"path/filepath"
	"strings"
	"testing"
)

// The owner's BLEEM.BIN is checked, kept in the card's SWIRL folder, put on the menu disc at Update SWIRL,
// seen by the scan, counted as a change waiting, and taken off again when it is removed.
func TestBleem(t *testing.T) {
	t.Setenv("LOCALAPPDATA", t.TempDir())
	t.Setenv("XDG_CACHE_HOME", os.Getenv("LOCALAPPDATA"))
	t.Setenv("HOME", os.Getenv("LOCALAPPDATA"))
	var logs []string
	logf := func(f string, a ...any) { logs = append(logs, f) }

	bleem := make([]byte, bleemMinSize+4096)
	rand.New(rand.NewSource(7)).Read(bleem)
	src := filepath.Join(t.TempDir(), "bleem.bin")
	os.WriteFile(src, bleem, 0o644)

	// files that are not Bleem, or that the menu could not start, are refused, each with its own reason
	short := make([]byte, bleemMinSize-1)
	rand.New(rand.NewSource(8)).Read(short)
	for name, c := range map[string]struct {
		body []byte
		want string
	}{
		"tiny.bin":  {[]byte("x"), "too small"},
		"swirl.bin": {append(bytes.Repeat([]byte{1}, 600<<10), []byte("SWIRL: %d games")...), "SWIRL's own program"},
		"image.bin": {append([]byte("SEGA SEGAKATANA "), bytes.Repeat([]byte{2}, 600<<10)...), "disc image"},
		"zero.bin":  {make([]byte, 600<<10), "empty"},
		"short.bin": {short, "at least"},
		"huge.bin":  {make([]byte, 16<<20+1), "too large"},
	} {
		p := filepath.Join(t.TempDir(), name)
		os.WriteFile(p, c.body, 0o644)
		root := t.TempDir()
		if err := SetBleem(root, p, logf); err == nil || !strings.Contains(err.Error(), c.want) {
			t.Fatalf("%s: %v", name, err)
		}
		if GetBleemInfo(root).Present {
			t.Fatalf("%s was kept", name)
		}
	}
	if err := SetBleem(t.TempDir(), filepath.Join(t.TempDir(), "missing.bin"), logf); err == nil {
		t.Fatal("a missing file was accepted")
	}

	card := t.TempDir()
	writeTestCDI(t, filepath.Join(card, "02", "disc.cdi"), "A GAME", "T-8101N")
	if err := installSwirl(card, "", false, logf); err != nil {
		t.Fatal(err)
	}
	if _, err := readDiscFile(filepath.Join(card, "01"), "BLEEM.BIN", 32<<20); err == nil {
		t.Fatal("BLEEM.BIN on the menu disc before any was added")
	}
	c, err := ScanCard(card)
	if err != nil || c.MenuBleem {
		t.Fatalf("scan before: %v %v", err, c)
	}
	before := menuInputs(card, c)["extras"]

	if err := SetBleem(card, src, logf); err != nil {
		t.Fatal(err)
	}
	if bi := GetBleemInfo(card); !bi.Present || bi.Bytes != int64(len(bleem)) {
		t.Fatalf("info %+v", bi)
	}
	if listDir(bleemDir(card))[0] != "BLEEM.BIN" || len(listDir(bleemDir(card))) != 1 {
		t.Fatalf("SWIRL/BLEEM holds %v", listDir(bleemDir(card)))
	}
	if menuInputs(card, c)["extras"] == before {
		t.Fatal("adding Bleem is not a change waiting")
	}
	if err := installSwirl(card, "", false, logf); err != nil {
		t.Fatal(err)
	}
	b, err := readDiscFile(filepath.Join(card, "01"), "BLEEM.BIN", 32<<20)
	if err != nil || !bytes.Equal(b, bleem) {
		t.Fatal("BLEEM.BIN not on the menu disc", err)
	}
	if !strings.Contains(strings.Join(logs, "\n"), "Added Bleem") {
		t.Fatal("not logged")
	}
	if c, err = ScanCard(card); err != nil || !c.MenuBleem {
		t.Fatalf("the scan does not see BLEEM.BIN on the menu disc: %v", err)
	}
	// a second update keeps it
	if err := installSwirl(card, "", false, logf); err != nil {
		t.Fatal(err)
	}
	if b, err := readDiscFile(filepath.Join(card, "01"), "BLEEM.BIN", 32<<20); err != nil || !bytes.Equal(b, bleem) {
		t.Fatal("BLEEM.BIN lost at the second update", err)
	}

	// removing it takes it off the next menu disc, although the old disc carried it
	if err := RemoveBleem(card); err != nil || GetBleemInfo(card).Present || !fileExists(bleemNone(card)) {
		t.Fatal("not removed", err)
	}
	if err := installSwirl(card, "", false, logf); err != nil {
		t.Fatal(err)
	}
	if _, err := readDiscFile(filepath.Join(card, "01"), "BLEEM.BIN", 32<<20); err == nil {
		t.Fatal("BLEEM.BIN still on the menu disc after Remove")
	}
	if c, err = ScanCard(card); err != nil || c.MenuBleem {
		t.Fatalf("scan after remove: %v", err)
	}
	// and adding it again clears the removal
	if err := SetBleem(card, src, logf); err != nil || fileExists(bleemNone(card)) {
		t.Fatal("the removal mark stayed", err)
	}
}
