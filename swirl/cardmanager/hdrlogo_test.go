package main

import (
	"image/color"
	"os"
	"path/filepath"
	"testing"
)

// The sheet: the orange logo in the top band as it is in the theme picture, the blue one below with the
// swirl blue and the text untouched, 32 KB, square twiddled RGB565 the menu's loader reads.
func TestHeaderLogoSheet(t *testing.T) {
	bg := os.Getenv("SWIRL_BG_U_L")
	if bg == "" {
		bg = filepath.Join(appDataDir(), "openmenu", "BG_U_L.PVR")
	}
	src, err := os.ReadFile(bg)
	if err != nil {
		t.Skip("no cached BG_U_L.PVR:", err)
	}
	sheet, err := buildHeaderLogoSheet(src)
	if err != nil {
		t.Fatal(err)
	}
	if len(sheet) != 32+hdrLogoSize*hdrLogoSize*2 {
		t.Fatalf("sheet is %d bytes", len(sheet))
	}
	img, err := decodePVR(sheet)
	if err != nil {
		t.Fatal(err)
	}
	orig, _ := decodePVR(src)
	orange, blue, text := 0, 0, 0
	for y := 0; y < hdrLogoH; y++ {
		for x := 0; x < hdrLogoW; x++ {
			o := orig.NRGBAAt(hdrLogoSrcX+x, hdrLogoSrcY+y)
			top := img.NRGBAAt(x, y)
			bot := img.NRGBAAt(x, hdrLogoBand+y)
			if near(top, o) == false {
				t.Fatalf("top band differs from the theme picture at %d,%d: %v vs %v", x, y, top, o)
			}
			_, s, v := rgbToHSV(o)
			if s > 0.18 && v > 0.15 {
				orange++
				if !(bot.B > bot.R+40 && bot.B > bot.G) {
					t.Fatalf("swirl pixel not blue at %d,%d: %v", x, y, bot)
				}
				blue++
			} else if !near(bot, o) {
				t.Fatalf("text or plate changed in the blue band at %d,%d: %v vs %v", x, y, bot, o)
			} else {
				text++
			}
		}
	}
	if orange < 80 || blue != orange || text < 1000 {
		t.Fatalf("orange %d blue %d text %d", orange, blue, text)
	}
	// the red band (2.18): the swirl red, text and plate untouched, and the mark in the last texel
	red := 0
	for y := 0; y < hdrLogoH; y++ {
		for x := 0; x < hdrLogoW; x++ {
			o := orig.NRGBAAt(hdrLogoSrcX+x, hdrLogoSrcY+y)
			r := img.NRGBAAt(x, 2*hdrLogoBand+y)
			_, s, v := rgbToHSV(o)
			if s > 0.18 && v > 0.15 {
				if h, _, _ := rgbToHSV(r); !(h > 0.95 || h < 0.03) || r.R <= r.G || r.R <= r.B {
					t.Fatalf("swirl pixel not red at %d,%d: %v", x, y, r)
				}
				red++
			} else if !near(r, o) {
				t.Fatalf("text or plate changed in the red band at %d,%d: %v vs %v", x, y, r, o)
			}
		}
	}
	if red != orange {
		t.Fatalf("red %d orange %d", red, orange)
	}
	if sheet[len(sheet)-2] != 0xFD || sheet[len(sheet)-1] != 0xFF {
		t.Fatalf("no red band mark: % x", sheet[len(sheet)-2:])
	}
	// outside the logos the sheet is the plate colour
	if c := img.NRGBAAt(120, 100); c.R < 240 || c.G < 240 || c.B < 240 {
		t.Fatalf("stray colour outside the logos: %v", c)
	}
}

// RGB565 loses the low bits; compare within that
func near(a, b color.NRGBA) bool {
	d := func(x, y uint8) int {
		if x > y {
			return int(x - y)
		}
		return int(y - x)
	}
	return d(a.R, b.R) <= 8 && d(a.G, b.G) <= 4 && d(a.B, b.B) <= 8
}

// The sheet without a ground (2.18): three bands, the swirl opaque in its band's colour, the lettering in the
// menu's light text colour, nothing but transparency where the white was, in the ARGB4444 layout.
func TestHeaderLogoBareSheet(t *testing.T) {
	bg := os.Getenv("SWIRL_BG_U_L")
	if bg == "" {
		bg = filepath.Join(appDataDir(), "openmenu", "BG_U_L.PVR")
	}
	src, err := os.ReadFile(bg)
	if err != nil {
		t.Skip("no cached BG_U_L.PVR:", err)
	}
	sheet, err := buildHeaderLogoBareSheet(src)
	if err != nil {
		t.Fatal(err)
	}
	if len(sheet) != 32+hdrLogoSize*hdrLogoSize*2 || sheet[24] != 2 || sheet[25] != 1 {
		t.Fatalf("sheet is %d bytes, format %d %d", len(sheet), sheet[24], sheet[25])
	}
	img, err := decodePVR(sheet)
	if err != nil {
		t.Fatal(err)
	}
	orig, _ := decodePVR(src)
	for band, hueOK := range map[int]func(h float64) bool{
		0: func(h float64) bool { return h > 0.03 && h < 0.12 }, // orange
		1: func(h float64) bool { return h > 0.52 && h < 0.63 }, // blue
		2: func(h float64) bool { return h > 0.94 || h < 0.03 }, // red
	} {
		swirl, text, clear := 0, 0, 0
		for y := 0; y < hdrLogoH; y++ {
			for x := 0; x < hdrLogoW; x++ {
				o := orig.NRGBAAt(hdrLogoSrcX+x, hdrLogoSrcY+y)
				p := img.NRGBAAt(x, band*hdrLogoBand+y)
				_, s, v := rgbToHSV(o)
				lum := (int(o.R)*30 + int(o.G)*59 + int(o.B)*11) / 100
				switch {
				case s > 0.18 && v > 0.15:
					if p.A >= 0x88 { // a solid swirl pixel: its band's hue
						if h, _, _ := rgbToHSV(p); !hueOK(h) {
							t.Fatalf("band %d swirl hue %.2f at %d,%d: %v", band, h, x, y, p)
						}
						swirl++
					}
				case lum > 245:
					if p.A > 0x22 {
						t.Fatalf("band %d: the white ground is still there at %d,%d: %v", band, x, y, p)
					}
					clear++
				case lum < 90:
					if p.A < 0xCC || p.R < 0xDD || p.G < 0xDD || p.B < 0xDD {
						t.Fatalf("band %d: lettering not light and solid at %d,%d: %v from %v", band, x, y, p, o)
					}
					text++
				}
			}
		}
		if swirl < 40 || text < 150 || clear < 1000 {
			t.Fatalf("band %d: swirl %d text %d clear %d", band, swirl, text, clear)
		}
	}
	if c := img.NRGBAAt(120, 110); c.A != 0 {
		t.Fatalf("not clear outside the logos: %v", c)
	}
}
