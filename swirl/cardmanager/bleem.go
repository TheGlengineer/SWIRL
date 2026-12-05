package main

// Bleem (2.18, issue #12). SWIRL can start a PlayStation disc through Bleemcast's BLEEM.BIN, but SWIRL can't
// include Bleem. Until now the only way to have it on the menu disc was a GDMENU disc that already carried it
// (carryGDMENUFiles). The owner now picks their own BLEEM.BIN once, the way CodeBreaker's PELICAN.BIN is
// picked; Card Manager keeps it in the card's SWIRL folder and puts it on the menu disc at every Update SWIRL.

import (
	"bytes"
	"errors"
	"fmt"
	"os"
	"path/filepath"
	"strings"
)

// bleemMinSize is the smallest BLEEM.BIN the menu will start: its controller table patch sits at 0x7079C and
// is under 256 bytes (BLEEM_MIN_SIZE in backend/gdemu_control.c).
const bleemMinSize = 0x7079C + 256

func bleemDir(root string) string  { return filepath.Join(root, editsDir, "BLEEM") }
func bleemPath(root string) string { return filepath.Join(bleemDir(root), "BLEEM.BIN") }

// bleemNone marks that the owner removed Bleem: the next Update SWIRL takes BLEEM.BIN off the menu disc, also
// one kept from a GDMENU card.
func bleemNone(root string) string { return filepath.Join(root, editsDir, "BLEEM.NONE") }

type BleemInfo struct {
	Present bool  `json:"present"`
	Bytes   int64 `json:"bytes"`
	OnDisc  bool  `json:"onDisc"` // the menu disc in 01 already carries a BLEEM.BIN (from a GDMENU card)
	Games   int   `json:"games"`  // PlayStation discs on the card, from the last scan
}

func GetBleemInfo(root string) BleemInfo {
	var bi BleemInfo
	if st, err := os.Stat(bleemPath(root)); err == nil && !st.IsDir() {
		bi.Present, bi.Bytes = true, st.Size()
	}
	return bi
}

// checkBleem refuses files that clearly are not Bleemcast's program, or that the menu could not start.
func checkBleem(b []byte) error {
	switch {
	case len(b) < 4096:
		return errors.New("this file is too small to be Bleem's BLEEM.BIN")
	case len(b) > 16<<20:
		return errors.New("this file is too large to be Bleem's BLEEM.BIN; pick the BLEEM.BIN file, not a disc image")
	case bytes.Contains(b, []byte("SWIRL: %d games")):
		return errors.New("this is SWIRL's own program, not Bleem")
	case bytes.HasPrefix(b, []byte("SEGA SEGAKATANA")) || bytes.Contains(b[:min(len(b), 64<<10)], []byte("SEGA SEGAKATANA")):
		return errors.New("this looks like a disc image; pick the BLEEM.BIN file from it")
	case len(b) < bleemMinSize:
		return fmt.Errorf("this BLEEM.BIN is %d bytes; SWIRL can only start one of at least %d bytes", len(b), bleemMinSize)
	}
	zero := true
	for _, c := range b[:4096] {
		if c != 0 {
			zero = false
			break
		}
	}
	if zero {
		return errors.New("this file is empty")
	}
	return nil
}

// SetBleem keeps the owner's BLEEM.BIN in the card's SWIRL folder.
func SetBleem(root, src string, log Logger) error {
	b, err := os.ReadFile(src)
	if err != nil {
		return fmt.Errorf("could not open %s", src)
	}
	if err := checkBleem(b); err != nil {
		return err
	}
	if err := os.MkdirAll(bleemDir(root), 0o755); err != nil {
		return err
	}
	tmp := bleemPath(root) + ".new"
	if err := os.WriteFile(tmp, b, 0o644); err != nil {
		os.Remove(tmp)
		return err
	}
	if err := os.Rename(tmp, bleemPath(root)); err != nil {
		os.Remove(tmp)
		return err
	}
	os.Remove(bleemNone(root))
	log("Kept Bleem. Click Update SWIRL to put it on the card.")
	return nil
}

func RemoveBleem(root string) error {
	if err := os.RemoveAll(bleemDir(root)); err != nil {
		return err
	}
	return os.WriteFile(bleemNone(root), nil, 0o644)
}

// addBleem puts the owner's BLEEM.BIN on the menu disc being built. Without one, a BLEEM.BIN the old menu
// disc already had (carried from a GDMENU card) is left as it is, unless the owner removed Bleem here.
func addBleem(root, data string, log Logger) error {
	present, removed := GetBleemInfo(root).Present, fileExists(bleemNone(root))
	if !present && !removed {
		return nil
	}
	had := false
	for _, e := range listDir(data) {
		if strings.EqualFold(e, "BLEEM.BIN") {
			os.Remove(filepath.Join(data, e))
			had = true
		}
	}
	if !present {
		if had {
			log("Took Bleem off the menu disc")
		}
		return nil
	}
	if err := copyFile(bleemPath(root), filepath.Join(data, "BLEEM.BIN")); err != nil {
		return err
	}
	log("Added Bleem")
	return nil
}
