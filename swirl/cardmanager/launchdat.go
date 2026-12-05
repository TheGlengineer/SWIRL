package main

// LAUNCH.DAT (2.18, G30, F24). The Start with and Video a game is started with can be chosen in the Edit
// window, not only on the console. SWIRL keeps its own launch options in SWIRL.DAT on the VMU, which Card
// Manager cannot write, so the PC's choices travel on the menu disc: one byte per slot, read by the menu as
// the game's starting point. A choice made on the console (X on the game page) still wins, and the file is
// optional: without it every game starts as the System settings say.
//
// Layout (ui/swirl/sw_lib.h): "SWLN", u16 version 1, u16 count, then count bytes indexed by slot number:
// bit 2 Game default video with bit 6 (video chosen), bits 3-4 the boot mode with bit 5 (boot chosen).

import (
	"encoding/binary"
	"os"
	"path/filepath"
	"strings"
)

const (
	launchBootSet  = 0x20
	launchVideoSet = 0x40
	launchDatName  = "LAUNCH.DAT"
)

// launchStarts are the Start with choices, by the name kept in games.json, with the menu's boot mode
// (SW_BOOT_*: 0 straight to the game, 1 animation, 2 SEGA screen, 3 both).
var launchStarts = map[string]int{"none": 0, "animation": 1, "license": 2, "both": 3}

// cleanLaunch keeps only choices the menu knows; anything else means "as the System settings say".
func cleanLaunch(start, video string) (string, string) {
	start, video = strings.ToLower(strings.TrimSpace(start)), strings.ToLower(strings.TrimSpace(video))
	if _, ok := launchStarts[start]; !ok {
		start = ""
	}
	if video != "vga" && video != "game" {
		video = ""
	}
	return start, video
}

// launchFlags is the byte for one game: 0 when nothing was chosen.
func launchFlags(e *GameEdit) byte {
	if e == nil {
		return 0
	}
	var f byte
	start, video := cleanLaunch(e.Start, e.Video)
	if start != "" {
		f |= byte(launchStarts[start]<<3) | launchBootSet
	}
	if video != "" {
		f |= launchVideoSet
		if video == "game" {
			f |= 4
		}
	}
	return f
}

// buildLaunchDat makes the file for the card's games, or nil when no game has a choice.
func buildLaunchDat(c *Card, edits *editStore) []byte {
	max, any := 0, false
	for _, g := range c.Games {
		if g.Slot > max {
			max = g.Slot
		}
	}
	slots := make([]byte, max+1)
	for _, g := range c.Games {
		e := edits.Games[g.Folder]
		if e == nil || e.Product != g.Product || g.Slot <= 0 {
			continue // an edit made against another disc in this folder is not this game's
		}
		if f := launchFlags(e); f != 0 {
			slots[g.Slot] = f
			any = true
		}
	}
	if !any {
		return nil
	}
	out := make([]byte, 8, 8+len(slots))
	copy(out, "SWLN")
	binary.LittleEndian.PutUint16(out[4:], 1)
	binary.LittleEndian.PutUint16(out[6:], uint16(len(slots)))
	return append(out, slots...)
}

// addLaunchDat writes LAUNCH.DAT into the menu disc's files, and takes an old one off when no game has a
// choice any more.
func addLaunchDat(root string, c *Card, data string, log Logger) error {
	for _, e := range listDir(data) {
		if strings.EqualFold(e, launchDatName) {
			os.Remove(filepath.Join(data, e))
		}
	}
	b := buildLaunchDat(c, loadEdits(root))
	if b == nil {
		return nil
	}
	if err := os.WriteFile(filepath.Join(data, launchDatName), b, 0o644); err != nil {
		return err
	}
	n := 0
	for _, f := range b[8:] {
		if f != 0 {
			n++
		}
	}
	log("Added the start settings of %d games", n)
	return nil
}
