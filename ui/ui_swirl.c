/*
 * SWIRL dashboard UI for openMenu.
 *
 * Tabs: Home (hero + carousel), Library (grid), Collections (sidebar + grid), System (settings).
 * Overlay: game detail with disc picker. Favorites and play history persist to the VMU (SWIRL.DAT).
 * Reads the same OPENMENU.INI / BOX.DAT / ICON.DAT / META.DAT as stock openMenu.
 */
#define _DEFAULT_SOURCE
#include "ui_swirl.h"

#include <arch/timer.h>
#include <arch/arch.h>
#include <arch/rtc.h>
#include <ctype.h>
#include <dc/maple.h>
#include <dc/maple/controller.h>
#include <dc/maple/vmu.h>
#include <dc/vmufs.h>
#include <malloc.h>
#include <math.h>
#include <dc/maple/keyboard.h>
#include <dc/maple/purupuru.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../backend/db_item.h"
#include "../backend/db_list.h"
#include "../backend/gd_item.h"
#include "../backend/gd_list.h"
#include "../backend/gdemu_control.h"
#include "../inc/dat_format.h"
#include "../texture/txr_manager.h"
#include "common.h"
#include "draw_prototypes.h"
#include "global_settings.h"
#include "swirl/sw_audio.h"
#include "swirl/sw_backdrop.h"
#include "swirl/sw_gfx.h"
#include "swirl/sw_trace.h"
#include "swirl/sw_utf8.h"
#include "swirl/sw_lang.h"
#include <dc/flashrom.h>
#include <dc/video.h>
#include "swirl/sw_lib.h"
#include "swirl/sw_vmu.h"
#include "swirl/sw_version.h"

extern image img_empty_boxart;
extern void reload_ui(void);

/* ---------- palette ---------- */
#define C_DEEP 0xFF05070D
#define C_TEXT 0xFFEEF1F7
#define C_WHITE 0xFFFFFFFF
#define C_DIM SW_ALPHA(C_TEXT, 0xB8)
#define C_FAINT SW_ALPHA(C_TEXT, 0x80)
/* accent colour: chosen in System, or set by the seasonal backdrop */
static uint32_t accent_col = 0xFFF28C28;
#define C_ORANGE accent_col
#define C_ORANGE_SOFT SW_ALPHA(accent_col, 0x40)
#define C_CHIP 0x24EEF1F7
#define C_PANEL 0xD00C1222
#define C_BTN_A 0xFFC8322F
#define C_BTN_B 0xFF2F63C8
#define C_BTN_X 0xFFC9A01C
#define C_BTN_Y 0xFF2C8A47

enum tab { TAB_HOME = 0, TAB_LIBRARY, TAB_COLLECTIONS, TAB_SYSTEM, TAB_COUNT };
static const int tab_names[TAB_COUNT] = {S_TAB_HOME, S_TAB_LIBRARY, S_TAB_COLLECTIONS, S_TAB_SYSTEM};

enum mode { MODE_TABS = 0, MODE_DETAIL, MODE_LAUNCH, MODE_PADTEST, MODE_OPTIONS, MODE_VMU, MODE_RESUME, MODE_DIAG };

#define MAX_LIST 4096 /* same as MAX_GAMES in sw_lib.c */
#define MAX_COLS 40

/* ---------- state ---------- */
static int tab = TAB_HOME;
static int mode = MODE_TABS;
static float tab_anim = 1.f;

/* home */
static int home_list[MAX_LIST];
static int home_len;
static int home_recent_len;
static int home_kind; /* what the list holds now: SW_HOME_*, or Recent then all games when the choice had no games */
static int home_sel;
static float home_scroll; /* animated index of the leftmost carousel slot */

/* library */
static int lib_list[MAX_LIST];
static int lib_len;
static int lib_sel;
static int lib_top_row;
static int lib_sort = SW_SORT_NAME;
#define LIB_COLS 6
#define LIB_ROWS 3

/* collections */
static sw_collection cols[MAX_COLS];
static int num_cols;
static int col_sel;
static int col_top;
static int col_focus_grid;
static int col_list[MAX_LIST];
static int col_len;
static int col_game_sel;
static int col_top_row;
#define COL_GRID_COLS 5
#define COL_GRID_ROWS 2
#define COL_SIDEBAR_ROWS 13

/* system */
static int sys_sel;
static int sys_style;

/* detail */
static int detail_game = -1;
static int detail_disc;
static const gd_item *detail_discs[9];
static int detail_num_discs;
static int detail_return_mode;

/* launch */
static const gd_item *launch_item;
static int launch_frames;
static int launch_from_detail;

/* input */
static unsigned int prev_btn;
static int hold_frames;
static int idle_frames;
static int saver_on; /* screen saver showing (see the screen saver section) */
static int saver_input(unsigned int btn, int pressed);
static void saver_start(void);
enum { SAVER_DRIFT = 0, SAVER_SHOWCASE, SAVER_SWIRL, SAVER_BOUNCE, SAVER_DIM, SAVER_COUNT };
static const int saver_names[] = {S_SAVER_DRIFT, S_SAVER_SHOWCASE, S_SAVER_SWIRL, S_SAVER_BOUNCE, S_SAVER_DIM};

/* focus tracking for large art + ambient colour */
static int focus_game = -1;
static int focus_frames;
static uint32_t amb_cur = 0xFF101828, amb_prev = 0xFF101828;
static float amb_t = 1.f;

/* toast */
static char toast[96];
static int toast_frames;

/* save debounce */
static int save_countdown;
static int save_tries; /* failed saves in a row (they are tried again a few times) */
static int save_last;  /* result of the failed save being tried again (the banner says why) */
/* The save banner, so nobody switches off with changes not yet on the VMU:
   "Unsaved changes. Saving in 3", then T(S_SAVING_WAIT) until 2 s after the save is really done, then
   the outcome (T(S_SAVED_TO_VMU), or why not). */
static int save_hold;          /* frames T(S_SAVING) stays up after the save finished */
static int save_outcome = 1;   /* result waiting to be shown once save_hold runs out (1 = none) */
static char save_msg[96];      /* the outcome, shown for save_msg_frames */
static int save_msg_kind;      /* the VMU screen for it: SW_VMU_SAVED, SW_VMU_NO_SPACE or SW_VMU_CHECK */
static int save_msg_frames;
static int saving_now;         /* a save that SWIRL waits for (style change, BIOS) is running */
static void idle_frame(void);

/* optional per game VMU screens made by SWIRL Card Manager */
static dat_file vmu_dat;
static int have_vmu_dat;

/* forward declarations for the new screens */
static void open_vmu_manager(void);
static void load_shots(const struct sw_game *g);
static int launch_is_custom(const struct sw_game *g);
static int dir_pressed(unsigned int btn);

/* surprise me */
static int surprise_frames, surprise_target;

/* quick resume */
static int resume_game = -1, resume_frames, resume_checked;

/* launch options sheet (per game settings, CodeBreaker) */
enum { OPT_PLAY = 0, OPT_CB, OPT_REGION, OPT_VIDEO, OPT_BOOT, OPT_RESET };
static int opt_items[8], opt_count, opt_sel;
static int have_cb = -1, have_bleem = -1;

/* screenshots (SHOT.DAT from SWIRL Card Manager): two 256x256 RGB565 PVRs per game, 4:3 picture on top */
#define SHOT_PVR_BYTES (32 + 256 * 256 * 2)
#define SHOT_CHUNK (2 * SHOT_PVR_BYTES)
static dat_file shot_dat;
static int have_shot_dat;
static image shot_img[2];
static int shot_count, shot_game = -1;
static uint8_t *shot_buf;

/* assets */
static image img_logo_src;
static int have_logo;
/* where the logo sits inside img_logo_src: the crop of openMenu's theme picture (cards written before 2.15), or
   a band of Card Manager's HDRLOGO.PVR sheet (row 0 the orange logo, row 32 the blue European one, row 64 the
   red one on a 2.18 sheet), chosen by the console's own region (F1) */
static int logo_x, logo_y;
static int logo_sheet; /* 1 when the logo comes from HDRLOGO.PVR, which holds the colours */
static int logo_red;   /* 1 when that sheet has the red band (written by Card Manager 2.18 on) */
/* the same three bands with no white ground (HDRLOGOA.PVR, ARGB4444, light text; 2.18): System > Logo background */
static image img_logo_bare;
static int logo_bare_ok;

/* the band of the logo sheet to show: the setting, or the console's region when it says By region */
static int logo_band(void) {
  if (!logo_sheet) return logo_y; /* the theme picture has the orange logo only */
  const int choice = sw_lib_prefs()->logo;
  if (choice == SW_LOGO_ORANGE) return 0;
  if (choice == SW_LOGO_BLUE) return 32;
  if (choice == SW_LOGO_RED && logo_red) return 64;
  return logo_y;
}

/* ---------- helpers ---------- */
static uint32_t mix(uint32_t a, uint32_t b, float t) {
  if (t <= 0.f) return a;
  if (t >= 1.f) return b;
  uint32_t r = 0;
  for (int s = 0; s < 32; s += 8) {
    float ca = (a >> s) & 0xFF, cb = (b >> s) & 0xFF;
    r |= ((uint32_t)(ca + (cb - ca) * t) & 0xFF) << s;
  }
  return r;
}

static float approach(float cur, float target, float rate) {
  float d = target - cur;
  if (d > -0.01f && d < 0.01f) return target;
  return cur + d * rate;
}

/* ---------- themes ---------- */
static const struct {
  int name;
  uint32_t col;
} accents[] = {{S_ACCENT_ORANGE, 0xFFF28C28}, {S_ACCENT_BLUE, 0xFF3A8FF0}, {S_ACCENT_GREEN, 0xFF3FB96B}, {S_ACCENT_PINK, 0xFFEA3C8F},
               {S_ACCENT_PURPLE, 0xFF9B6CF0}, {S_ACCENT_RED, 0xFFE0584A}, {S_ACCENT_GOLD, 0xFFE8B822}, {S_ACCENT_TEAL, 0xFF2EC4B6}};
#define NUM_ACCENTS ((int)(sizeof(accents) / sizeof(accents[0])))
static void apply_theme(void) {
  sw_prefs *p = sw_lib_prefs();
  static int lang_applied = -1;
  if (p->lang != lang_applied) { /* the saved language (also when SWIRL.DAT arrives from a late card) */
    sw_lang_select(p->lang);
    lang_applied = p->lang;
  }
  accent_col = accents[p->accent % NUM_ACCENTS].col;
  sw_bd_apply(p);
  {
    uint32_t c;
    if (sw_bd_season_accent(&c)) accent_col = c; /* the Seasonal backdrop sets the accent */
  }
  sw_bd_set_accent(accent_col);
  sw_audio_settings(p->music, p->music_vol, p->sfx, p->sfx_vol);
}

static const char *save_banner(char *buf, int len) {
  if (saving_now || sw_lib_busy() || save_hold > 0)
    return T(S_SAVING_WAIT);
  if (save_msg_frames > 0)
    return save_msg;
  if (save_countdown > 0 && sw_lib_dirty()) {
    const int secs = (save_countdown + 59) / 60;
    if (save_tries > 0)
      snprintf(buf, len, T(S_RETRY_IN), save_last == -7 || save_last == -1 ? T(S_VMU_BUSY) : T(S_NOT_SAVED), secs);
    else
      snprintf(buf, len, T(S_UNSAVED_IN), secs);
    return buf;
  }
  return NULL;
}

/* the VMU shows the same save status as the banner, animated */
static void vmu_status(void) {
  int kind = SW_VMU_NONE, arg = 0;
  if (mode == MODE_LAUNCH) {
    kind = SW_VMU_NONE;
  } else if (saving_now || sw_lib_busy()) {
    kind = SW_VMU_WRITING;
  } else if (save_hold > 0) {
    kind = SW_VMU_SAVING;
  } else if (save_msg_frames > 0) {
    kind = save_msg_kind;
  } else if (save_countdown > 0 && sw_lib_dirty()) {
    if (save_tries > 0) {
      kind = SW_VMU_BUSY;
    } else {
      kind = SW_VMU_COUNTDOWN;
      arg = save_countdown;
    }
  }
  sw_vmu_overlay(kind, arg);
}

/* every launcher calls this first: the music stops and the VMU thread ends, so nothing of SWIRL's is running
   when the console is handed over (the Classic styles use it too once SWIRL has run) */
static void before_launch(void) {
  sw_mem_check("before launch");
  sw_trace("launch: stopping music");
  sw_audio_shutdown();
  sw_mem_check("after music");
  sw_trace("launch: stopping VMU screen");
  sw_vmu_shutdown();
  sw_mem_check("after VMU screen");
}

static void show_toast(const char *msg) {
  int n = strlen(msg);
  if (n > (int)sizeof(toast) - 1) n = sw_utf8_boundary(msg, sizeof(toast) - 1);
  memcpy(toast, msg, n);
  toast[n] = 0;
  toast_frames = 120;
}

static sw_game *G(int idx) {
  return sw_lib_game(idx);
}

static int get_small(const sw_game *g, image *img) {
  txr_get_small(g->item->product, img);
  return img->texture && img->texture != img_empty_boxart.texture;
}

static int get_large(const sw_game *g, image *img) {
  txr_get_large(g->item->product, img);
  return img->texture && img->texture != img_empty_boxart.texture;
}

/* Box art: the sharp 256x256 cover is read from BOX.DAT only once the selection has settled, so fast
 * scrolling never waits on the SD card. Until then the 128x128 icon stands in. To avoid a visible jump from
 * soft to sharp, covers that are already in memory show sharp at once, the neighbours of the selection are
 * read ahead while the menu is idle, and a cover that still has to load fades in over the icon. */
static int large_cached(const sw_game *g) {
  return g && txr_large_cached(g->item->product);
}

static unsigned frame_no;
static const sw_game *sharp_g;
static int sharp_t;
static unsigned sharp_frame;
#define SHARP_STEPS 8

/* 0 = icon only, 1 = sharp cover only, in between = cross fade */
static float art_sharp(const sw_game *g, int threshold) {
  if (g != sharp_g) {
    sharp_g = g;
    sharp_t = large_cached(g) ? SHARP_STEPS : 0;
    sharp_frame = frame_no;
  } else if (sharp_frame != frame_no) {
    sharp_frame = frame_no;
    if (sharp_t == 0 && focus_frames > threshold)
      sharp_t = 1;
    else if (sharp_t > 0 && sharp_t < SHARP_STEPS)
      sharp_t++;
  }
  return (float)sharp_t / SHARP_STEPS;
}

static void prefetch_large(const sw_game *g) {
  if (g && !large_cached(g)) {
    image img;
    get_large(g, &img);
  }
}

/* average colour of a cover texture sitting in video RAM (RGB565 / ARGB1555 / ARGB4444, not VQ) */
static uint32_t cover_color(const image *img, uint32_t fallback) {
  if (!img->texture || img->texture == img_empty_boxart.texture)
    return fallback;
  if (img->format & PVR_TXRFMT_VQ_ENABLE)
    return fallback;
  /* 32 bit aligned reads only: texture RAM sits behind the 64 bit bus */
  const volatile uint32_t *px32 = (const volatile uint32_t *)((uintptr_t)img->texture & ~3u);
  uint32_t n = img->width * img->height;
  uint32_t r = 0, g = 0, b = 0, cnt = 0;
  uint32_t pf = img->format & (7 << 27);
  for (uint32_t i = 97; i < n; i += n / 61 + 1, cnt++) {
    uint16_t v = (uint16_t)(px32[i >> 1] & 0xFFFF);
    if (pf == PVR_TXRFMT_RGB565) {
      r += (v >> 11 & 31) * 255 / 31; g += (v >> 5 & 63) * 255 / 63; b += (v & 31) * 255 / 31;
    } else if (pf == PVR_TXRFMT_ARGB4444) {
      r += (v >> 8 & 15) * 17; g += (v >> 4 & 15) * 17; b += (v & 15) * 17;
    } else {
      r += (v >> 10 & 31) * 255 / 31; g += (v >> 5 & 31) * 255 / 31; b += (v & 31) * 255 / 31;
    }
  }
  if (!cnt) return fallback;
  r /= cnt; g /= cnt; b /= cnt;
  /* push toward a rich, darker tone so text stays readable */
  uint32_t mx = r > g ? (r > b ? r : b) : (g > b ? g : b);
  if (mx < 40) mx = 40;
  float k = 150.f / mx;
  r = (uint32_t)(r * k); g = (uint32_t)(g * k); b = (uint32_t)(b * k);
  if (r > 255) r = 255;
  if (g > 255) g = 255;
  if (b > 255) b = 255;
  return 0xFF000000 | (r << 16) | (g << 8) | b;
}

static void set_focus(int game_idx) {
  if (game_idx == focus_game)
    return;
  focus_game = game_idx;
  focus_frames = 0;
  sw_game *g = G(game_idx);
  if (!g)
    return;
  image img;
  uint32_t c = g->color;
  if (get_small(g, &img))
    c = cover_color(&img, g->color);
  amb_prev = mix(amb_prev, amb_cur, amb_t);
  amb_cur = c;
  amb_t = 0.f;

  /* VMU: title in up to two lines of ~7 characters */
  char l1[16] = {0}, l2[16] = {0}, name[64];
  sw_utf8_fold_ascii(name, sizeof(name), g->item->name); /* the pixel font is ASCII: É reads as E */
  int n = 0;
  const char *p = name;
  while (*p && n < 7) {
    const char *sp = strchr(p, ' ');
    int wl = sp ? (int)(sp - p) : (int)strlen(p);
    if (n && n + 1 + wl > 8) break;
    if (n) l1[n++] = ' ';
    for (int i = 0; i < wl && n < 15; i++) l1[n++] = p[i];
    p += wl;
    while (*p == ' ') p++;
    if (n >= 8) break;
  }
  strncpy(l2, p, 15);
  if (have_vmu_dat) {
    static uint8_t bits[192] __attribute__((aligned(32)));
    if (DAT_read_file_by_ID(&vmu_dat, g->item->product, bits)) {
      sw_vmu_bitmap(bits, g->item->product);
      return;
    }
  }
  sw_vmu_text("SWIRL", l1, l2[0] ? l2 : NULL, g->discs > 1 ? "MULTI DISC" : "A:PLAY");
}

/* ---------- rumble ---------- */
static void rumble(void) {
  if (!sw_lib_prefs()->rumble)
    return;
  maple_device_t *dev = maple_enum_type(0, MAPLE_FUNC_PURUPURU);
  if (!dev)
    return;
  purupuru_effect_t e;
  e.raw = 0;
  e.motor = 1;
  e.fpow = 4;
  e.conv = true;
  e.freq = 26;
  e.inc = 0;
  purupuru_rumble(dev, &e);
}

/* ---------- building lists ---------- */
static void build_home(void) {
  static int tmp[MAX_LIST];
  /* System > Home shows (2.18): only the recently played games, or the favorites. With none of those yet, Home
     shows what it always did, so it is never empty on a card with games. */
  home_kind = sw_prefs_home(sw_lib_prefs());
  if (home_kind == SW_HOME_RECENT) {
    home_len = home_recent_len = sw_lib_view_recent(home_list, 10);
    if (home_len > 0) { if (home_sel >= home_len) home_sel = home_len - 1; return; }
  } else if (home_kind == SW_HOME_FAVORITES) {
    home_recent_len = 0;
    home_len = sw_lib_view_favorites(home_list, sw_prefs_home_sort(sw_lib_prefs()));
    if (home_len > 0) { if (home_sel >= home_len) home_sel = home_len - 1; return; }
  }
  home_kind = SW_HOME_RECENT_ALL;
  home_recent_len = sw_lib_view_recent(home_list, 10);
  int n = sw_lib_view_all(tmp, sw_prefs_home_sort(sw_lib_prefs())); /* System > Home order (2.18), by name unless chosen */
  home_len = home_recent_len;
  for (int i = 0; i < n && home_len < MAX_LIST; i++) {
    int dup = 0;
    for (int j = 0; j < home_recent_len; j++)
      if (home_list[j] == tmp[i]) { dup = 1; break; }
    if (!dup) home_list[home_len++] = tmp[i];
  }
  if (home_sel >= home_len) home_sel = home_len ? home_len - 1 : 0;
}

static void build_library(void) {
  lib_len = sw_lib_view_all(lib_list, lib_sort);
  if (lib_sel >= lib_len) lib_sel = lib_len ? lib_len - 1 : 0;
}

static void build_collection(void) {
  num_cols = sw_lib_collections(cols, MAX_COLS);
  if (col_sel >= num_cols) col_sel = num_cols ? num_cols - 1 : 0;
  col_len = num_cols ? sw_lib_view_collection(cols[col_sel].id, col_list, SW_SORT_NAME) : 0;
  if (col_game_sel >= col_len) col_game_sel = col_len ? col_len - 1 : 0;
}

static void rebuild_all(void) {
  build_home();
  build_library();
  build_collection();
}

/* ---------- common drawing ---------- */
static void draw_placeholder(const sw_game *g, float x, float y, float w, float h, int text) {
  sw_rrect(x, y, w, h, 6, g->color);
  sw_glow(x + w * 0.5f, y + h * 0.42f, w * 0.42f, 0x55FFFFFF);
  if (text) {
    float size = w >= 150 ? 15 : 12;
    int font = w >= 150 ? SWF_BODY : SWF_SMALL;
    sw_rect(x, y + h - size * 2 - 8, w, size * 2 + 8, 0x70000000);
    sw_text_wrap(font, x + 6, y + h - size * 2 - 5, size, C_WHITE, g->item->name, w - 12, size + 1, 2);
  }
}

/* cover: small icon or large art, rounded, with optional ring. sharp: 0 icon, 1 large art, between = fade */
static void draw_cover(const sw_game *g, float x, float y, float s, float sharp, int ring, float alpha) {
  image sm, lg;
  int okl = sharp > 0.f && get_large(g, &lg);
  int oks = !(okl && sharp >= 0.999f) && get_small(g, &sm);
  const float old_fade = sw_get_fade();
  sw_set_fade(old_fade * alpha);
  sw_shadow(x, y + 5, s, s, s * 0.09f + 4, 0x90000000);
  if (ring)
    sw_rrect(x - 3, y - 3, s + 6, s + 6, 8, C_ORANGE);
  const float rad = s >= 150 ? 6 : 4;
  if (oks)
    sw_image_rounded(&sm, x, y, s, s, rad, C_WHITE);
  if (okl) {
    if (oks)
      sw_set_fade(old_fade * alpha * sharp);
    sw_image_rounded(&lg, x, y, s, s, rad, C_WHITE);
  }
  if (!oks && !okl)
    draw_placeholder(g, x, y, s, s, s >= 60);
  sw_set_fade(old_fade);
}

static float draw_chip(float x, float y, const char *s, uint32_t bg, uint32_t fg) {
  float w = sw_text_width(SWF_SMALL, 12, s) + 16;
  sw_rrect(x, y, w, 20, 10, bg);
  sw_text(SWF_SMALL, x + 8, y + 3, 12, fg, s);
  return w;
}

static float draw_chips(const sw_game *g, float x, float y, float max_w) {
  char buf[32];
  float cx = x;
  const char *genre = sw_lib_genre_name(g);
  const char *items[6];
  int n = 0;
  if (genre) items[n++] = genre;
  int pl = sw_lib_players(g);
  static char pbuf[20];
  if (pl == 1) { items[n++] = T(S_ONE_PLAYER); }
  else if (pl > 1) { snprintf(pbuf, sizeof(pbuf), T(S_N_PLAYERS), pl); items[n++] = pbuf; }
  static char dbuf[12];
  if (g->discs > 1) { snprintf(dbuf, sizeof(dbuf), T(S_N_DISCS), g->discs); items[n++] = dbuf; }
  if (g->item->vga[0] == '1') items[n++] = T(S_VGA);
  if (g->meta && (g->meta->accessories & ACCESORIES_JUMP_PACK)) items[n++] = T(S_JUMP_PACK);
  if (g->meta && g->meta->network) items[n++] = T(S_ONLINE);
  for (int i = 0; i < n; i++) {
    float w = sw_text_width(SWF_SMALL, 12, items[i]) + 16;
    if (cx + w > x + max_w) break;
    cx += draw_chip(cx, y, items[i], C_CHIP, C_TEXT) + 6;
  }
  if (sw_lib_is_fav(g)) {
    snprintf(buf, sizeof(buf), T(S_FAVORITE));
    float w = sw_text_width(SWF_SMALL, 12, buf) + 16;
    if (cx + w <= x + max_w)
      cx += draw_chip(cx, y, buf, SW_ALPHA(C_ORANGE, 0x40), mix(C_ORANGE, C_WHITE, 0.55f)) + 6;
  }
  return cx - x;
}

static float draw_button_hint(float x, float y, uint32_t col, const char *btn, const char *label, uint32_t label_col) {
  sw_circle(x + 9, y + 9, 9, col);
  uint32_t tc = (col == C_BTN_X) ? 0xFF1A1A1A : C_WHITE;
  sw_text_center(SWF_SMALL, x + 9, y + 3, 11, tc, btn);
  float w = sw_text(SWF_SMALL, x + 24, y + 2, 12, label_col, label);
  return 24 + w + 16;
}

static void draw_footer(const char *const *items, int n, const char *right) {
  float x = 32;
  for (int i = 0; i < n; i++) {
    x += sw_text(SWF_SMALL, x, 452, 12, C_DIM, items[i]) + 20;
  }
  if (right)
    sw_text_right(SWF_SMALL, 608, 452, 12, C_DIM, right);
}

/* the colour behind everything: from the selected cover, a fixed night blue, or the season */
static uint32_t ambient_color(void) {
  return sw_bd_ambient(mix(amb_prev, amb_cur, amb_t));
}

static void draw_ambient(uint32_t base) {
  /* the backdrop: a soft glow in the cover's colour, the chosen motion, the shading that keeps the text
     readable (sw_backdrop.c) */
  sw_bd_draw(base, mix(amb_prev, amb_cur, amb_t), mode == MODE_TABS && tab == TAB_HOME);
}

static void draw_header(void) {
  /* logo plate: the Sega Dreamcast logo is taken from the NTSC-U theme background on the SD card */
  if (have_logo && logo_bare_ok && (sw_lib_prefs()->opts5 & SW_OPT5_LOGO_BARE)) {
    /* no plate: the logo itself on the header, from the sheet that carries its own transparency */
    const int band = logo_band();
    const float v0 = (float)band / img_logo_bare.height, v1 = (float)(band + 20) / img_logo_bare.height;
    sw_image_uv(&img_logo_bare, 32, 23, 114, 20, 0.f, v0, 114.f / img_logo_bare.width, v1, C_WHITE, C_WHITE, C_WHITE, C_WHITE);
  } else if (have_logo) {
    sw_rrect(32, 20, 122, 26, 5, 0xFFFFFFFF);
    const int band = logo_band();
    const float u0 = (float)logo_x / img_logo_src.width, v0 = (float)band / img_logo_src.height;
    const float u1 = (float)(logo_x + 114) / img_logo_src.width, v1 = (float)(band + 20) / img_logo_src.height;
    sw_image_uv(&img_logo_src, 36, 23, 114, 20, u0, v0, u1, v1, C_WHITE, C_WHITE, C_WHITE, C_WHITE);
  } else {
    sw_text(SWF_HEAD, 32, 20, 20, C_WHITE, T(S_STYLE_SWIRL));
  }

  float x = 168;
  sw_rrect(x, 25, 16, 16, 3, 0x24EEF1F7);
  sw_text_center(SWF_SMALL, x + 8, 26, 11, C_TEXT, "L");
  x += 24;
  /* the tab names in a translation can be longer than the English: the size comes down until the row,
     the R badge and the four port dots end short of the clock */
  float size = 14, gap = 14;
  for (;;) {
    float total = 0;
    for (int i = 0; i < TAB_COUNT; i++)
      total += sw_text_width(SWF_UI, size, T(tab_names[i])) + gap;
    if (x + total + 16 + 30 + 36 <= 540 || size <= 10.5f)
      break;
    size -= 0.5f;
    gap = 10;
  }
  for (int i = 0; i < TAB_COUNT; i++) {
    int on = (i == tab) && mode != MODE_DETAIL && mode != MODE_OPTIONS;
    float w = sw_text_width(SWF_UI, size, T(tab_names[i]));
    sw_text(SWF_UI, x, 25 + (14 - size) / 2, size, on ? C_WHITE : C_DIM, T(tab_names[i]));
    if (on)
      sw_rect(x, 45, w, 2, C_ORANGE);
    x += w + gap;
  }
  sw_rrect(x, 25, 16, 16, 3, 0x24EEF1F7);
  sw_text_center(SWF_SMALL, x + 8, 26, 11, C_TEXT, "R");

  /* controller ports */
  float px = x + 30;
  for (int p = 0; p < 4; p++) {
    maple_device_t *d = maple_enum_dev(p, 0);
    int on = d && (d->info.functions & MAPLE_FUNC_CONTROLLER);
    sw_circle(px + p * 9, 33, 3.f, on ? C_ORANGE : 0x4DEEF1F7);
  }
  /* clock from the Dreamcast system clock */
  time_t t = rtc_unix_secs();
  struct tm tmv;
  gmtime_r(&t, &tmv);
  if (tmv.tm_year + 1900 >= 2000) {
    char buf[16];
    if (sw_lib_prefs()->clock24)
      snprintf(buf, sizeof(buf), "%02d:%02d", tmv.tm_hour, tmv.tm_min);
    else {
      int h = tmv.tm_hour % 12;
      snprintf(buf, sizeof(buf), "%d:%02d %s", h ? h : 12, tmv.tm_min, tmv.tm_hour < 12 ? "AM" : "PM");
    }
    sw_text_right(SWF_UI, 608, 25, 14, C_TEXT, buf);
  }
}

/* ---------- HOME ---------- */
static const char *home_label(int pos, const sw_game *g, char *buf, int len) {
  sw_stat *s = sw_stat_get(g, 0);
  if (pos < home_recent_len && s && s->last) {
    if (pos == 0) return T(S_CONTINUE_PLAYING);
    char d[20];
    sw_lib_format_last_played(s->last, d, sizeof(d));
    snprintf(buf, len, T(S_LAST_PLAYED), d);
    return buf;
  }
  if (s && s->fav) return T(S_FAVORITE);
  const char *genre = sw_lib_genre_name(g);
  return genre ? genre : T(S_YOUR_LIBRARY);
}

static void draw_home(float slide) {
  if (home_len <= 0) {
    sw_text(SWF_HEAD, 32, 120, 20, C_WHITE, T(S_NO_GAMES));
    sw_text_wrap(SWF_BODY, 32, 150, 15, C_DIM, T(S_NO_GAMES_HELP), 420, 20, 3);
    return;
  }
  sw_game *g = G(home_list[home_sel]);
  set_focus(home_list[home_sel]);
  float ox = slide;

  /* text column */
  char lbuf[40];
  const char *label = home_label(home_sel, g, lbuf, sizeof(lbuf));
  char upper[40];
  int i;
  for (i = 0; label[i] && i < 39; i++) upper[i] = toupper((unsigned char)label[i]);
  upper[i] = 0;
  sw_text(SWF_SMALL, 32 + ox, 78, 12, C_ORANGE, upper);
  int lines = sw_text_wrap(SWF_TITLE, 32 + ox, 96, 30, C_WHITE, g->item->name, 330, 34, 2);
  float y = 96 + lines * 34 + 8;
  draw_chips(g, 32 + ox, y, 340);
  y += 30;
  const char *desc = sw_lib_desc(g);
  if (desc)
    sw_text_wrap(SWF_BODY, 32 + ox, y, 15, SW_ALPHA(C_TEXT, 0xDC), desc, 330, 19, lines > 1 ? 2 : 3);
  else {
    char info[64];
    snprintf(info, sizeof(info), T(S_SLOT_ON_CARD), g->item->slot_num);
    sw_text(SWF_BODY, 32 + ox, y, 15, C_DIM, info);
  }
  float bx = 32 + ox;
  bx += draw_button_hint(bx, 282, C_BTN_A, "A", T(S_PLAY), C_TEXT);
  bx += draw_button_hint(bx, 282, C_BTN_Y, "Y", sw_lib_is_fav(g) ? T(S_UNFAVORITE) : T(S_FAVORITE), C_TEXT);
  draw_button_hint(bx, 282, C_BTN_X, "X", T(S_DETAILS), C_TEXT);

  /* hero cover + reflection */
  const float sharp = art_sharp(g, 12);
  draw_cover(g, 400, 66, 208, sharp, 0, 1.f);
  {
    image img;
    int ok = sharp >= 0.5f ? get_large(g, &img) : get_small(g, &img);
    if (ok)
      sw_image_uv(&img, 400, 280, 208, 34, 0.f, 1.f, 1.f, 0.84f, 0x48FFFFFF, 0x48FFFFFF, 0x00FFFFFF, 0x00FFFFFF);
    else
      sw_grad_v(400, 280, 208, 34, SW_ALPHA(g->color, 0x48), SW_ALPHA(g->color, 0x00));
  }

  /* carousel */
  const char *row = home_kind == SW_HOME_FAVORITES ? T(S_COL_FAVORITES) : (home_sel < home_recent_len ? T(S_RECENTLY_PLAYED) : T(S_ALL_GAMES));
  float lw = sw_text(SWF_UI, 32, 318, 14, C_TEXT, row);
  char cnt[32];
  if (home_kind != SW_HOME_RECENT_ALL)
    snprintf(cnt, sizeof(cnt), T(S_N_GAMES), home_len);
  else if (home_sel < home_recent_len)
    snprintf(cnt, sizeof(cnt), T(S_THEN_ALL_GAMES), sw_lib_count());
  else
    snprintf(cnt, sizeof(cnt), T(S_N_GAMES), sw_lib_count());
  sw_text(SWF_SMALL, 32 + lw + 10, 320, 12, C_FAINT, cnt);

  const float small = 76, big = 96, gap = 12;
  float target = home_sel - 1;
  if (target < 0) target = 0;
  if (target > home_len - 6) target = home_len - 6 > 0 ? home_len - 6 : 0;
  home_scroll = approach(home_scroll, target, 0.25f);
  int first = (int)home_scroll - 1;
  if (first < 0) first = 0;
  float x = 32 - (home_scroll - first) * (small + gap);
  for (int k = first; k < home_len && x < 660; k++) {
    int sel = (k == home_sel);
    float s = sel ? big : small;
    float yy = 436 - s;
    if (x + s > -10) {
      float a = 1.f;
      if (x < 32) a = 1.f - (32 - x) / (small + gap);
      if (x + s > 608) a = 1.f - (x + s - 608) / (small + gap);
      if (a < 0.f) a = 0.f;
      if (k == home_recent_len && home_recent_len > 0)
        sw_rect(x - gap / 2 - 1, 350, 2, 80, 0x30EEF1F7);
      draw_cover(G(home_list[k]), x, yy, s, 0, sel, a);
    }
    x += s + gap;
  }

  char pos[24];
  snprintf(pos, sizeof(pos), T(S_POS_OF), home_sel + 1, home_len);
  const char *foot[] = {T(S_FOOT_TABS), T(S_FOOT_BROWSE), (sw_lib_prefs()->opts5 & SW_OPT5_HOME_SKIP) ? T(S_FOOT_SKIP) : T(S_FOOT_SURPRISE), T(S_FOOT_SETTINGS)};
  draw_footer(foot, 4, pos);
}

/* ---------- LIBRARY ---------- */
static const int sort_names[SW_SORT_COUNT] = {S_SORT_NAME, S_SORT_RECENT, S_SORT_MOST, S_SORT_YEAR, S_SORT_CARD};

static void draw_game_strip(const sw_game *g, float x, float y, float w) {
  sw_rrect(x, y, w, 58, 8, C_PANEL);
  sw_text_clip(SWF_HEAD, x + 14, y + 8, 20, C_WHITE, g->item->name, w - 28);
  float cx = x + 14;
  sw_stat *s = sw_stat_get(g, 0);
  char buf[64];
  if (s && s->plays) {
    char d[20];
    sw_lib_format_last_played(s->last, d, sizeof(d));
    if (s->plays == 1) snprintf(buf, sizeof(buf), T(S_PLAYED_ONCE), d);
    else snprintf(buf, sizeof(buf), T(S_PLAYED_TIMES), s->plays, d);
  } else if (g->year_ok) {
    snprintf(buf, sizeof(buf), T(S_RELEASED_NOT_PLAYED), g->year);
  } else {
    snprintf(buf, sizeof(buf), T(S_NOT_PLAYED));
  }
  float cw = draw_chips(g, cx, y + 33, w * 0.55f);
  sw_text_clip(SWF_SMALL, cx + cw + 6, y + 36, 12, C_DIM, buf, w - 28 - cw - 6);
}

static void draw_library(float slide) {
  char head[48];
  snprintf(head, sizeof(head), T(S_N_GAMES), lib_len);
  float w = sw_text(SWF_HEAD, 32 + slide, 64, 20, C_WHITE, T(S_TAB_LIBRARY));
  sw_text(SWF_SMALL, 32 + slide + w + 10, 70, 12, C_DIM, head);
  char sbuf[40];
  snprintf(sbuf, sizeof(sbuf), T(S_SORT_PREFIX), T(sort_names[lib_sort]));
  sw_text_right(SWF_SMALL, 608, 70, 12, C_DIM, sbuf);
  if (lib_len <= 0)
    return;
  int row = lib_sel / LIB_COLS;
  if (row < lib_top_row) lib_top_row = row;
  if (row >= lib_top_row + LIB_ROWS) lib_top_row = row - LIB_ROWS + 1;
  const float tile = 84, gap = 12, x0 = 32, y0 = 98;
  for (int r = 0; r < LIB_ROWS; r++) {
    for (int c = 0; c < LIB_COLS; c++) {
      int idx = (lib_top_row + r) * LIB_COLS + c;
      if (idx >= lib_len) break;
      draw_cover(G(lib_list[idx]), x0 + slide + c * (tile + gap), y0 + r * (tile + gap), tile, 0, idx == lib_sel, 1.f);
    }
  }
  /* scrollbar */
  int rows_total = (lib_len + LIB_COLS - 1) / LIB_COLS;
  if (rows_total > LIB_ROWS) {
    float h = 276.f * LIB_ROWS / rows_total;
    float yy = 98 + 276.f * lib_top_row / rows_total;
    sw_rrect(620, 98, 4, 276, 2, 0x20EEF1F7);
    sw_rrect(620, yy, 4, h, 2, 0x90EEF1F7);
  }
  sw_game *g = G(lib_list[lib_sel]);
  set_focus(lib_list[lib_sel]);
  draw_game_strip(g, 32, 382, 576);
  const char *foot[] = {T(S_FOOT_TABS), T(S_FOOT_SORT), T(S_FOOT_FAVORITE), T(S_FOOT_TYPE_TO_JUMP)};
  draw_footer(foot, 4, T(S_FOOT_OPEN));
}

/* ---------- COLLECTIONS ---------- */
static void draw_collections(float slide) {
  /* sidebar */
  sw_rrect(32 + slide, 64, 176, 372, 8, C_PANEL);
  if (col_sel < col_top) col_top = col_sel;
  if (col_sel >= col_top + COL_SIDEBAR_ROWS) col_top = col_sel - COL_SIDEBAR_ROWS + 1;
  for (int i = 0; i < COL_SIDEBAR_ROWS && col_top + i < num_cols; i++) {
    int ci = col_top + i;
    float y = 74 + i * 27;
    int on = ci == col_sel;
    if (on) {
      sw_rect(32 + slide, y, 176, 26, SW_ALPHA(C_ORANGE, col_focus_grid ? 0x16 : 0x2E));
      sw_rect(32 + slide, y, 3, 26, C_ORANGE);
    }
    sw_text_clip(SWF_SMALL, 46 + slide, y + 6, 13, on ? C_WHITE : SW_ALPHA(C_TEXT, 0xD0), cols[ci].name, 120);
    char n[8];
    snprintf(n, sizeof(n), "%d", cols[ci].count);
    sw_text_right(SWF_SMALL, 198 + slide, y + 7, 12, C_FAINT, n);
  }
  if (num_cols <= 0)
    return;

  /* title */
  float w = sw_text(SWF_HEAD, 226 + slide, 64, 20, C_WHITE, cols[col_sel].name);
  char sub[24];
  snprintf(sub, sizeof(sub), col_len == 1 ? T(S_ONE_GAME) : T(S_N_GAMES), col_len);
  sw_text(SWF_SMALL, 226 + slide + w + 10, 70, 12, C_DIM, sub);

  if (col_len <= 0) {
    const char *msg = cols[col_sel].id == 1 ? T(S_FAV_EMPTY) : T(S_NOTHING_HERE);
    sw_text_wrap(SWF_BODY, 226 + slide, 110, 15, C_DIM, msg, 380, 20, 3);
    const char *foot[] = {T(S_FOOT_TABS), T(S_FOOT_COLLECTIONS)};
    draw_footer(foot, 2, NULL);
    return;
  }
  int row = col_game_sel / COL_GRID_COLS;
  if (row < col_top_row) col_top_row = row;
  if (row >= col_top_row + COL_GRID_ROWS) col_top_row = row - COL_GRID_ROWS + 1;
  const float tile = 68, gap = 10, x0 = 226, y0 = 100;
  for (int r = 0; r < COL_GRID_ROWS; r++) {
    for (int c = 0; c < COL_GRID_COLS; c++) {
      int idx = (col_top_row + r) * COL_GRID_COLS + c;
      if (idx >= col_len) break;
      draw_cover(G(col_list[idx]), x0 + slide + c * (tile + gap) + 2, y0 + r * (tile + gap + 8), tile, 0,
                 col_focus_grid && idx == col_game_sel, 1.f);
    }
  }
  /* detail panel */
  sw_game *g = G(col_list[col_game_sel]);
  set_focus(col_list[col_game_sel]);
  float px = 226 + slide, py = 270, pw = 382;
  sw_rrect(px, py, pw, 166, 8, C_PANEL);
  float tw = sw_text_clip(SWF_HEAD, px + 16, py + 12, 17, C_WHITE, g->item->name, pw - 110);
  if (g->year_ok) {
    char yb[8];
    snprintf(yb, sizeof(yb), "%u", g->year);
    sw_text(SWF_SMALL, px + 16 + tw + 10, py + 16, 12, C_FAINT, yb);
  }
  draw_chips(g, px + 16, py + 40, pw - 32);
  const char *desc = sw_lib_desc(g);
  if (!desc) desc = T(S_NO_META);
  sw_text_wrap(SWF_BODY, px + 16, py + 68, 14, SW_ALPHA(C_TEXT, 0xDC), desc, pw - 32, 18, 3);
  sw_stat *s = sw_stat_get(g, 0);
  char buf[64];
  if (s && s->plays) {
    char d[20];
    sw_lib_format_last_played(s->last, d, sizeof(d));
    if (s->plays == 1) snprintf(buf, sizeof(buf), T(S_PLAYED_ONCE), d);
    else snprintf(buf, sizeof(buf), T(S_PLAYED_TIMES), s->plays, d);
  } else
    snprintf(buf, sizeof(buf), T(S_NOT_PLAYED));
  sw_text(SWF_SMALL, px + 16, py + 144, 12, C_FAINT, buf);

  if (col_focus_grid) {
    const char *foot[] = {T(S_FOOT_TABS), T(S_FOOT_BACK_COLLECTIONS), T(S_FOOT_FAVORITE)};
    draw_footer(foot, 3, T(S_FOOT_OPEN));
  } else {
    const char *foot[] = {T(S_FOOT_TABS), T(S_FOOT_COLLECTIONS), T(S_FOOT_RIGHT_GAMES)};
    draw_footer(foot, 3, T(S_FOOT_OPEN));
  }
}

/* ---------- SYSTEM ---------- */
enum {
  SYS_STYLE = 0, SYS_ACCENT, SYS_BACKDROP, SYS_MOTION, SYS_PIC_DIM, SYS_LOGO, SYS_LOGO_PLATE, SYS_QUALITY, SYS_REFRESH, SYS_MUSIC, SYS_MUSIC_VOL,
  SYS_SFX, SYS_SFX_VOL, SYS_RESUME, SYS_HOME, SYS_HOME_SORT, SYS_HOME_SKIP, SYS_CLOCK, SYS_LANGUAGE, SYS_RUMBLE, SYS_START, SYS_VIDEO, SYS_BEEP, SYS_GAMEID, SYS_ATTRACT,
  SYS_SAVER_STYLE, SYS_SAVER_TIME, SYS_SAVER_TEST, SYS_VMU, SYS_SAVE, SYS_PADTEST, SYS_BIOS, SYS_DIAG, SYS_COUNT
};
#define SYS_ROWS 9
static int sys_top;
/* the rows shown: all of them, except Picture dim, which exists only while a picture is the backdrop, and TV
   refresh (below) */
static int sys_rows[SYS_COUNT], sys_nrows;
/* TV refresh is offered only where there is a choice: a European console on a TV cable (the menu runs at
   60 Hz everywhere else) */
static int pal_tv = -1;
static void sys_build_rows(void) {
  const int pic = sw_lib_prefs()->picture != 0;
  if (pal_tv < 0) pal_tv = flashrom_get_region() == FLASHROM_REGION_EUROPE && vid_check_cable() != CT_VGA;
  sys_nrows = 0;
  for (int i = 0; i < SYS_COUNT; i++)
    if ((pic || i != SYS_PIC_DIM) && (pal_tv || i != SYS_REFRESH) && (logo_sheet || i != SYS_LOGO_PLATE)) sys_rows[sys_nrows++] = i;
  if (sys_sel >= sys_nrows) sys_sel = sys_nrows - 1;
}
/* the Backdrop row cycles the built in backdrops, then the pictures on the disc by name */
static int backdrop_index(const sw_prefs *p) {
  return p->picture ? BACKDROP_COUNT + p->picture - 1 : p->backdrop;
}
static void backdrop_set(sw_prefs *p, int idx) {
  const int n = BACKDROP_COUNT + sw_bd_picture_count();
  idx = (idx % n + n) % n;
  if (idx < BACKDROP_COUNT) {
    p->backdrop = (uint8_t)idx;
    p->picture = 0;
  } else {
    p->picture = (uint8_t)(idx - BACKDROP_COUNT + 1);
    p->pic_dim = (uint8_t)sw_bd_picture_dim(p->picture); /* the darkening chosen in Card Manager */
  }
}
static const int style_names[] = {S_STYLE_SWIRL, S_STYLE_LIST, S_STYLE_GRID, S_STYLE_GDMENU};
static const int style_values[] = {UI_SWIRL, UI_LINE_DESC, UI_GRID3, UI_GDMENU};

static const int boot_names[] = {S_BOOT_NONE, S_BOOT_ANIMATION, S_BOOT_LICENSE, S_BOOT_BOTH}; /* by SW_BOOT_* */

static const char *sys_value(int i, char *buf, int len) {
  sw_prefs *p = sw_lib_prefs();
  openmenu_settings *s = settings_get();
  switch (i) {
    case SYS_STYLE:
      if (style_values[sys_style] != UI_SWIRL && !settings_style_ready(style_values[sys_style])) {
        snprintf(buf, len, T(S_NEEDS_UPDATE), T(style_names[sys_style]));
        return buf;
      }
      return T(style_names[sys_style]);
    case SYS_ACCENT: {
      uint32_t c;
      return sw_bd_season_accent(&c) ? T(S_SET_BY_SEASON) : T(accents[p->accent % NUM_ACCENTS].name);
    }
    case SYS_BACKDROP:
      if (p->picture) {
        if (sw_bd_picture_failed()) {
          snprintf(buf, len, T(S_PIC_FAILED), sw_bd_picture_name(p->picture));
          return buf;
        }
        return sw_bd_picture_name(p->picture);
      }
      if (p->backdrop == BACKDROP_SEASONAL) {
        snprintf(buf, len, T(S_SEASONAL_PREFIX), T(sw_bd_season_name()));
        return buf;
      }
      return T(sw_bd_backdrop_name(p->backdrop));
    case SYS_MOTION: return p->motion_off ? T(S_OFF) : T(S_ON);
    case SYS_PIC_DIM: snprintf(buf, len, T(S_N_OF_10), p->pic_dim); return buf;
    case SYS_LOGO:
      if (!logo_sheet) return have_logo ? T(S_LOGO_OLD) : T(S_LOGO_NONE);
      if (p->logo == SW_LOGO_ORANGE) return T(S_LOGO_ORANGE);
      if (p->logo == SW_LOGO_BLUE) return T(S_LOGO_BLUE);
      if (p->logo == SW_LOGO_RED && logo_red) return T(S_LOGO_RED); /* a sheet from before 2.18 has no red band */
      return logo_y ? T(S_LOGO_REGION_BLUE) : T(S_LOGO_REGION_ORANGE);
    case SYS_QUALITY: return p->quality ? T(S_QUALITY_STANDARD) : T(S_QUALITY_HIGH);
    case SYS_REFRESH: return sw_prefs_pal50(p) ? T(S_REFRESH_50) : T(S_REFRESH_60);
    case SYS_MUSIC: return !sw_audio_has_music() ? T(S_NO_MUSIC) : (p->music ? T(S_ON) : T(S_OFF));
    case SYS_MUSIC_VOL: snprintf(buf, len, T(S_N_OF_10), p->music_vol); return buf;
    case SYS_SFX: return p->sfx ? T(S_ON) : T(S_OFF);
    case SYS_SFX_VOL: snprintf(buf, len, T(S_N_OF_10), p->sfx_vol); return buf;
    case SYS_RESUME: return p->resume ? T(S_RESUME_LAST) : T(S_RESUME_HOME);
    case SYS_HOME_SORT: return T(sort_names[sw_prefs_home_sort(p)]);
    case SYS_HOME_SKIP: return (p->opts5 & SW_OPT5_HOME_SKIP) ? T(S_HOME_SKIP_ON) : T(S_HOME_SKIP_OFF);
    case SYS_LOGO_PLATE: return ((p->opts5 & SW_OPT5_LOGO_BARE) && logo_bare_ok) ? T(S_LOGO_PLATE_NONE) : T(S_LOGO_PLATE_WHITE);
    case SYS_HOME: {
      static const int names[SW_HOME_COUNT] = {S_HOME_RECENT_ALL, S_HOME_RECENT, S_HOME_FAVORITES};
      return T(names[sw_prefs_home(p)]);
    }
    case SYS_CLOCK: return p->clock24 ? T(S_CLOCK_24) : T(S_CLOCK_12);
    case SYS_LANGUAGE:
      if (p->lang == SW_LANG_AUTO) {
        snprintf(buf, len, T(S_LANG_AUTO), sw_lang_name(sw_lang_current()));
        return buf;
      }
      if (!sw_lang_available(p->lang)) {
        snprintf(buf, len, T(S_LANG_MISSING), sw_lang_name(p->lang));
        return buf;
      }
      return sw_lang_name(p->lang);
    case SYS_RUMBLE: return p->rumble ? T(S_ON) : T(S_OFF);
    case SYS_START: return T(boot_names[sw_lib_launch_default().boot & 3]);
    case SYS_VIDEO: return p->video ? T(S_VIDEO_DEFAULT) : T(S_VIDEO_VGA);
    case SYS_BEEP: return s->beep == BEEP_ON ? T(S_ON) : T(S_OFF);
    case SYS_GAMEID: return p->gameid_off ? T(S_OFF) : T(S_ON);
    case SYS_ATTRACT: return p->attract ? T(S_ON) : T(S_OFF);
    case SYS_SAVER_STYLE: return T(saver_names[p->saver_style % SAVER_COUNT]);
    case SYS_SAVER_TIME: snprintf(buf, len, T(S_AFTER_MIN), p->saver_min); return buf;
    case SYS_SAVER_TEST: return T(S_PRESS_A);
    case SYS_SAVE: return sw_lib_save_status(buf, len);
    case SYS_DIAG:
      if (!sw_warn_count()) return T(S_NO_WARNINGS);
      snprintf(buf, len, sw_warn_count() == 1 ? T(S_ONE_WARNING) : T(S_N_WARNINGS), sw_warn_count());
      return buf;
    default: return "";
  }
}

static const int sys_names[SYS_COUNT] = {S_SYS_STYLE, S_SYS_ACCENT, S_SYS_BACKDROP, S_SYS_MOTION, S_SYS_PIC_DIM,
                                           S_SYS_LOGO, S_SYS_LOGO_PLATE, S_SYS_QUALITY, S_SYS_REFRESH, S_SYS_MUSIC, S_SYS_MUSIC_VOL,
                                           S_SYS_SFX, S_SYS_SFX_VOL, S_SYS_RESUME, S_SYS_HOME, S_SYS_HOME_SORT, S_SYS_HOME_SKIP, S_SYS_CLOCK, S_SYS_LANGUAGE,
                                           S_SYS_RUMBLE, S_SYS_START, S_SYS_VIDEO, S_SYS_BEEP, S_SYS_GAMEID, S_SYS_ATTRACT, S_SYS_SAVER_STYLE,
                                           S_SYS_SAVER_TIME, S_SYS_SAVER_TEST, S_SYS_VMU,
                                           S_SYS_SAVE, S_SYS_PADTEST, S_SYS_BIOS, S_SYS_DIAG};

static void show_logo_on_vmu(void) {
  sw_vmu_show_logo();
  focus_game = -1; /* so the game's picture comes back when you leave */
}

static void draw_system(float slide) {
  show_logo_on_vmu();
  sw_text(SWF_HEAD, 32 + slide, 64, 20, C_WHITE, T(S_TAB_SYSTEM));
  sys_build_rows();
  if (sys_sel < sys_top) sys_top = sys_sel;
  if (sys_sel >= sys_top + SYS_ROWS) sys_top = sys_sel - SYS_ROWS + 1;
  if (sys_top > sys_nrows - SYS_ROWS) sys_top = sys_nrows - SYS_ROWS > 0 ? sys_nrows - SYS_ROWS : 0;
  sw_rrect(32 + slide, 98, 330, SYS_ROWS * 36 + 14, 8, C_PANEL);
  for (int r = 0; r < SYS_ROWS && sys_top + r < sys_nrows; r++) {
    int i = sys_rows[sys_top + r];
    float y = 105 + r * 36;
    int on = sys_top + r == sys_sel;
    const int child = i == SYS_PIC_DIM; /* under Backdrop, like the screen saver rows */
    if (on) {
      sw_rrect(38 + slide, y, 318, 32, 6, SW_ALPHA(C_ORANGE, 0x2E));
      sw_rect(38 + slide, y + 6, 3, 20, C_ORANGE);
    }
    const float lw = sw_text(SWF_UI, 52 + slide + (child ? 14 : 0), y + 8, 14, on ? C_WHITE : SW_ALPHA(C_TEXT, 0xD0), T(sys_names[i])) + (child ? 14 : 0);
    char buf[64];
    const char *v = sys_value(i, buf, sizeof(buf));
    if (v[0]) {
      float vw = sw_text_width(SWF_SMALL, 12, v);
      const float avail = 342 - 14 - (52 + lw + 12); /* a translated value never runs into its label */
      const char *full = v;
      if (vw > avail && avail > 30) {
        vw = avail;
        v = NULL;
      }
      if (i < SYS_VMU && i != SYS_SAVER_TEST && on) {
        sw_text(SWF_SMALL, 342 + slide - vw - 14, y + 10, 12, C_ORANGE, "<");
        sw_text(SWF_SMALL, 342 + slide + 2, y + 10, 12, C_ORANGE, ">");
      }
      uint32_t sc;
      if (i == SYS_ACCENT && !sw_bd_season_accent(&sc))
        sw_circle(342 + slide - vw - 26, y + 16, 5, C_ORANGE);
      if (v)
        sw_text_right(SWF_SMALL, 342 + slide, y + 10, 12, on ? C_WHITE : C_DIM, v);
      else
        sw_text_clip(SWF_SMALL, 342 + slide - vw, y + 10, 12, on ? C_WHITE : C_DIM, full, vw);
    }
  }
  if (sys_nrows > SYS_ROWS) {
    float h = (SYS_ROWS * 36.f) * SYS_ROWS / sys_nrows;
    float yy = 105 + (SYS_ROWS * 36.f) * sys_top / sys_nrows;
    sw_rrect(356 + slide, 105, 3, SYS_ROWS * 36, 1.5f, 0x20EEF1F7);
    sw_rrect(356 + slide, yy, 3, h, 1.5f, 0x90EEF1F7);
  }

  /* library stats card */
  float x = 380 + slide;
  sw_rrect(x, 98, 228, 200, 8, C_PANEL);
  sw_text(SWF_UI, x + 16, 110, 14, C_WHITE, T(S_PANEL_LIBRARY));
  int total = sw_lib_count(), favs = 0, played = 0, plays = 0;
  for (int i = 0; i < total; i++) {
    sw_stat *s = sw_stat_get(G(i), 0);
    if (s) {
      favs += s->fav ? 1 : 0;
      played += s->plays ? 1 : 0;
      plays += s->plays;
    }
  }
  const char *labels[4] = {T(S_GAMES_ON_CARD), T(S_FAVORITES), T(S_GAMES_PLAYED), T(S_TOTAL_LAUNCHES)};
  int vals[4] = {total, favs, played, plays};
  for (int i = 0; i < 4; i++) {
    sw_text(SWF_SMALL, x + 16, 140 + i * 36, 12, C_DIM, labels[i]);
    char b[12];
    snprintf(b, sizeof(b), "%d", vals[i]);
    sw_text_right(SWF_HEAD, x + 212, 134 + i * 36, 20, C_WHITE, b);
  }
  sw_rrect(x, 310, 228, 126, 8, C_PANEL);
  sw_text(SWF_UI, x + 16, 322, 14, C_WHITE, T(S_ABOUT));
  /* "Version 2.16" as one literal stays in the binary whatever the language: the Card Manager reads the
     version of the menu on a card from it (swirlRelease in card.go) */
  static const char marker[] = "Version " SWIRL_VERSION;
  char ver[48];
  snprintf(ver, sizeof(ver), T(S_VERSION), marker + 8);
  sw_text_right(SWF_SMALL, x + 212, 324, 12, C_DIM, ver);
  /* the full version and the build id, so a photo of this panel says exactly what is on the card (the
     Diagnostics screen shows the same) */
  snprintf(ver, sizeof(ver), T(S_BUILD), SWIRL_VERSION_STR, SWIRL_BUILD);
  sw_text(SWF_SMALL, x + 16, 340, 11, C_DIM, ver);
  sw_text(SWF_SMALL, x + 16, 357, 12, C_TEXT, "Created by Glen Huszar");
  sw_text(SWF_SMALL, x + 16, 373, 12, C_ORANGE, "github.com/TheGlengineer");
  sw_text_wrap(SWF_SMALL, x + 16, 391, 11, C_DIM,
               T(S_CREDITS), 196, 13, 2);
  {
    char db[40];
    const int n = sw_warn_count();
    if (n) snprintf(db, sizeof(db), n == 1 ? T(S_DIAG_ONE) : T(S_DIAG_N), n);
    else snprintf(db, sizeof(db), T(S_DIAG_NONE));
    sw_text(SWF_SMALL, x + 16, 421, 11, n ? C_ORANGE : C_DIM, db);
  }

  const char *foot[] = {T(S_FOOT_TABS), T(S_FOOT_CHANGE), T(S_FOOT_SELECT)};
  draw_footer(foot, 3, NULL);
}

/* ---------- DETAIL ---------- */
static void open_detail(int game_idx, int ret_mode) {
  detail_game = game_idx;
  detail_return_mode = ret_mode;
  sw_game *g = G(game_idx);
  sw_lib_disc_list(g, detail_discs, &detail_num_discs, 9);
  detail_disc = 0;
  mode = MODE_DETAIL;
  tab_anim = 0.f;
  set_focus(game_idx);
}

static void draw_detail(float slide) {
  sw_game *g = G(detail_game);
  if (!g) return;
  float ox = slide;
  /* cover and VMU preview */
  draw_cover(g, 32 + ox, 64, 176, art_sharp(g, 6), 0, 1.f);
  sw_text(SWF_SMALL, 32 + ox, 258, 12, C_FAINT, T(S_VMU_PREVIEW));
  sw_rrect(32 + ox, 276, 150, 102, 8, 0xFF53664F);
  sw_rrect(35 + ox, 279, 144, 96, 6, 0xFF9FB89A);
  sw_image_uv(sw_vmu_preview(), 35 + ox, 279, 144, 96, 0.f, 0.f, 48.f / 64.f, 1.f, 0xFF1D2A1B, 0xFF1D2A1B, 0xFF1D2A1B, 0xFF1D2A1B);
  if (g->meta && g->meta->vmu_blocks) {
    char b[32];
    /* the most blocks the game can take when it keeps several save files comes from LAUNCH.DAT (Card Manager),
       never from the META record's spare byte, which holds stray values in the community database */
    const int vmax = sw_lib_vmu_max(g);
    if (vmax > g->meta->vmu_blocks)
      snprintf(b, sizeof(b), T(S_NEEDS_BLOCKS_RANGE), g->meta->vmu_blocks, vmax);
    else
      snprintf(b, sizeof(b), g->meta->vmu_blocks == 1 ? T(S_NEEDS_ONE_BLOCK) : T(S_NEEDS_BLOCKS), g->meta->vmu_blocks);
    sw_text(SWF_SMALL, 32 + ox, 386, 12, C_DIM, b);
  }

  /* text column */
  float x = 232 + ox, w = 376;
  int lines = sw_text_wrap(SWF_TITLE, x, 60, 28, C_WHITE, g->item->name, w, 32, 2);
  float y = 60 + lines * 32 + 4;
  char meta[80];
  const char *reg = strchr(g->item->region, 'U') ? T(S_REGION_USA) : (strchr(g->item->region, 'J') ? T(S_REGION_JAPAN) : (strchr(g->item->region, 'E') ? T(S_REGION_EUROPE) : g->item->region));
  if (g->year_ok)
    snprintf(meta, sizeof(meta), T(S_META_FULL), g->year, reg, g->item->slot_num);
  else
    snprintf(meta, sizeof(meta), T(S_META_SHORT), reg, g->item->slot_num);
  sw_text(SWF_SMALL, x, y, 12, C_DIM, meta);
  y += 24;
  draw_chips(g, x, y, w);
  y += 32;
  const char *desc = sw_lib_desc(g);
  if (!desc) desc = T(S_NO_META);
  load_shots(g);
  int max_lines = g->discs > 1 ? 6 : 9;
  if (shot_count) max_lines = g->discs > 1 ? 2 : 4;
  int dl = sw_text_wrap(SWF_BODY, x, y, 15, SW_ALPHA(C_TEXT, 0xE0), desc, w, 19, max_lines);
  y += dl * 19 + 10;
  if (shot_count) {
    float sh_w = (w - 12) / 2.f, sh_h = sh_w * 0.75f;
    float room = (g->discs > 1 ? 360.f : 420.f) - (y + 36);
    if (sh_h > room) { sh_h = room; sh_w = sh_h / 0.75f; }
    sw_text(SWF_SMALL, x, y, 12, C_FAINT, T(S_SCREENS));
    for (int i = 0; i < shot_count; i++) {
      float sx = x + i * (sh_w + 12), sy = y + 18;
      sw_shadow(sx, sy + 3, sh_w, sh_h, 8, 0x80000000);
      sw_image_uv(&shot_img[i], sx, sy, sh_w, sh_h, 0.f, 0.f, 1.f, 0.75f, C_WHITE, C_WHITE, C_WHITE, C_WHITE);
    }
    y += 18 + sh_h + 10;
  }

  sw_stat *s = sw_stat_get(g, 0);
  char buf[64];
  if (s && s->plays) {
    char d[20];
    sw_lib_format_last_played(s->last, d, sizeof(d));
    if (s->plays == 1) snprintf(buf, sizeof(buf), T(S_PLAYED_ONCE), d);
    else snprintf(buf, sizeof(buf), T(S_PLAYED_TIMES), s->plays, d);
  } else
    snprintf(buf, sizeof(buf), T(S_NOT_PLAYED));
  sw_text(SWF_SMALL, x, y, 12, C_FAINT, buf);

  if (detail_num_discs > 1) {
    float dy = 374;
    sw_text(SWF_SMALL, x, dy, 12, C_FAINT, T(S_CHOOSE_DISC));
    for (int i = 0; i < detail_num_discs; i++) {
      float bx = x + i * 48;
      int on = i == detail_disc;
      sw_rrect(bx, dy + 18, 40, 32, 5, on ? C_ORANGE : 0x1FEEF1F7);
      char n[4];
      snprintf(n, sizeof(n), "%d", detail_discs[i]->disc[0] - '0');
      sw_text_center(SWF_UI, bx + 20, dy + 26, 14, on ? 0xFF1A0F05 : C_TEXT, n);
    }
  }

  float bx = 32;
  char play[24];
  if (detail_num_discs > 1)
    snprintf(play, sizeof(play), T(S_PLAY_DISC), detail_discs[detail_disc]->disc[0] - '0');
  else
    snprintf(play, sizeof(play), T(S_PLAY));
  if (is_psx_disc(detail_discs[detail_disc]))
    snprintf(play, sizeof(play), T(S_PLAY_BLEEM));
  bx += draw_button_hint(bx, 448, C_BTN_A, "A", play, C_TEXT);
  bx += draw_button_hint(bx, 448, C_BTN_X, "X", launch_is_custom(g) ? T(S_OPTIONS_CUSTOM) : T(S_OPTIONS), C_TEXT);
  bx += draw_button_hint(bx, 448, C_BTN_Y, "Y", sw_lib_is_fav(g) ? T(S_UNFAVORITE) : T(S_FAVORITE), C_TEXT);
  draw_button_hint(bx, 448, C_BTN_B, "B", T(S_BACK), C_TEXT);
  char slot[24];
  snprintf(slot, sizeof(slot), T(S_SLOT_ON_SD), detail_discs[detail_disc]->slot_num);
  sw_text_right(SWF_SMALL, 608, 452, 12, C_DIM, slot);
}

/* ---------- launch ---------- */
enum { KIND_NORMAL = 0, KIND_CB, KIND_BLEEM };
static int launch_kind;
static launch_opts launch_o;

static void begin_launch_kind(const sw_game *g, const gd_item *disc, int kind) {
  if (is_psx_disc(disc)) {
    if (have_bleem < 0) have_bleem = bleem_available();
    if (!have_bleem) {
      show_toast(T(S_NO_BLEEM));
      return;
    }
    kind = KIND_BLEEM;
  }
  sw_launch l = sw_lib_launch_get(g);
  launch_o.region = l.region;
  launch_o.vga = l.vga;
  launch_o.boot = l.boot;
  sw_lib_mark_played(g);
  launch_item = disc;
  launch_kind = kind;
  launch_frames = 0;
  launch_from_detail = (mode == MODE_DETAIL || mode == MODE_OPTIONS);
  mode = MODE_LAUNCH;
  rumble();
  sw_audio_sfx(SW_SFX_SELECT);
  sw_vmu_text("SWIRL", "LOADING", NULL, NULL);
}

static void begin_launch(const sw_game *g, const gd_item *disc) {
  begin_launch_kind(g, disc, KIND_NORMAL);
}

static void draw_launch(void) {
  sw_rect(0, 0, 640, 480, 0xC005070D);
  const char *what = launch_kind == KIND_CB ? T(S_STARTING_CB) : (launch_kind == KIND_BLEEM ? T(S_STARTING_BLEEM) : T(S_STARTING));
  sw_text_center(SWF_SMALL, 320, 214, 12, C_ORANGE, what);
  sw_text_center(SWF_HEAD, 320, 232, 20, C_WHITE, launch_item ? launch_item->name : "");
  sw_text_center(SWF_SMALL, 320, 262, 12, C_DIM, T(S_SAVING_HISTORY));
}

/* Launch in steps so the TV hears nothing sudden: fade the music, stop the sound chip while it is
   silent, save to the VMU (a blocking write), then hand over to the game. */
static void tick_launch(void) {
  static int saved_at;
  launch_frames++;
  if (launch_frames == 1) {
    sw_audio_fade_out();
    saved_at = 0;
  }
  if (launch_frames < 4 || (!sw_audio_quiet() && launch_frames < 40))
    return;
  if (!saved_at) {
    sw_audio_shutdown();
    sw_vmu_freeze(1); /* the game gets the VMU as it is; nothing more is sent, and no "saving" picture */
    sw_lib_save(); /* SWIRL.DAT and openMenu's settings; the launch screen stays up until it is done */
    saved_at = launch_frames;
    return;
  }
  if (launch_frames < saved_at + 2 || !launch_item)
    return;
  switch (launch_kind) {
    case KIND_CB: dreamcast_launch_cb((gd_item *)launch_item); break;
    case KIND_BLEEM: bleem_launch((gd_item *)launch_item); break;
    default: dreamcast_launch_disc_ex((gd_item *)launch_item, &launch_o); break;
  }
  /* only returns when the drive did not switch, the disc did not become ready, or a launcher file was missing */
  sw_vmu_freeze(0);
  sw_vmu_init(); /* the VMU thread was ended for the hand over */
  mode = MODE_TABS;
  sw_audio_init();
  show_toast(gdemu_launch_error() ? gdemu_launch_error() : T(S_NO_LAUNCHER));
}

/* ---------- surprise me ---------- */
static void surprise_me(void) {
  if (home_len < 2)
    return;
  surprise_target = rand() % home_len;
  if (surprise_target == home_sel)
    surprise_target = (surprise_target + 1) % home_len;
  surprise_frames = 42;
  sw_audio_sfx(SW_SFX_SURPRISE);
}

static void tick_surprise(void) {
  if (surprise_frames <= 0)
    return;
  surprise_frames--;
  if (surprise_frames > 0) {
    /* spin through a few covers, slowing down */
    int step = surprise_frames > 24 ? 3 : (surprise_frames > 10 ? 5 : 8);
    if (surprise_frames % step == 0)
      home_sel = rand() % home_len;
  } else {
    home_sel = surprise_target;
    show_toast(T(S_SURPRISE_PICK));
  }
}

/* ---------- quick resume ---------- */
static void draw_resume(void) {
  sw_game *g = G(resume_game);
  if (!g) return;
  sw_rect(0, 0, 640, 480, 0xD005070D);
  draw_cover(g, 232, 92, 176, 1, 0, 1.f);
  sw_text_center(SWF_SMALL, 320, 292, 12, C_ORANGE, T(S_RESUMING));
  sw_text_center(SWF_HEAD, 320, 310, 20, C_WHITE, g->item->name);
  char b[40];
  snprintf(b, sizeof(b), T(S_STARTING_IN), resume_frames / 60 + 1);
  sw_text_center(SWF_BODY, 320, 342, 15, C_DIM, b);
  sw_rrect(220, 370, 200, 4, 2, 0x30EEF1F7);
  sw_rrect(220, 370, 200.f * resume_frames / 300.f, 4, 2, C_ORANGE);
  float x = 226;
  x += draw_button_hint(x, 392, C_BTN_A, "A", T(S_START_NOW), C_TEXT);
  draw_button_hint(x, 392, C_BTN_B, "B", T(S_STAY), C_TEXT);
}

static void play_game(int game_idx, int ret_mode);

static void tick_resume(void) {
  if (mode != MODE_RESUME)
    return;
  if (--resume_frames <= 0) {
    mode = MODE_TABS;
    play_game(resume_game, MODE_TABS);
  }
}

/* ---------- launch options sheet ---------- */
static const int region_names[] = {S_REGION_DEFAULT, S_REGION_JAPAN, S_REGION_USA, S_REGION_EUROPE};

static void open_options(void) {
  sw_game *g = G(detail_game);
  if (!g) return;
  if (have_cb < 0) have_cb = codebreaker_available();
  opt_count = 0;
  opt_items[opt_count++] = OPT_PLAY;
  /* shown even without PELICAN.BIN, greyed out, so people can find out how to add it */
  if (!is_psx_disc(detail_discs[detail_disc])) opt_items[opt_count++] = OPT_CB;
  if (!is_psx_disc(detail_discs[detail_disc])) {
    opt_items[opt_count++] = OPT_REGION;
    opt_items[opt_count++] = OPT_VIDEO;
    opt_items[opt_count++] = OPT_BOOT;
    opt_items[opt_count++] = OPT_RESET;
  }
  opt_sel = 0;
  mode = MODE_OPTIONS;
}

static void draw_options(void) {
  sw_game *g = G(detail_game);
  if (!g) return;
  sw_launch l = sw_lib_launch_get(g);
  const float w = 400, x = 120, row = 38;
  const float h = 70 + opt_count * row + 40;
  const float y = 240 - h / 2;
  sw_rect(0, 0, 640, 480, 0x9005070D);
  sw_rrect(x, y, w, h, 12, 0xF80C1222);
  sw_text(SWF_HEAD, x + 20, y + 16, 18, C_WHITE, T(S_LAUNCH_OPTIONS));
  sw_text_clip(SWF_SMALL, x + 20, y + 42, 12, C_DIM, g->item->name, w - 40);
  for (int i = 0; i < opt_count; i++) {
    float ry = y + 66 + i * row;
    int on = i == opt_sel;
    if (on) {
      sw_rrect(x + 10, ry, w - 20, row - 4, 6, SW_ALPHA(C_ORANGE, 0x2E));
      sw_rect(x + 10, ry + 7, 3, row - 18, C_ORANGE);
    }
    const char *label = "", *val = "";
    switch (opt_items[i]) {
      case OPT_PLAY: label = T(S_PLAY); break;
      case OPT_CB:
        label = T(S_PLAY_CB);
        if (!have_cb) val = T(S_ADD_IN_CM);
        break;
      case OPT_REGION: label = T(S_OPT_REGION); val = T(region_names[l.region & 3]); break;
      case OPT_VIDEO: label = T(S_OPT_VIDEO); val = l.vga ? T(S_VIDEO_VGA) : T(S_VIDEO_DEFAULT); break;
      case OPT_BOOT: label = T(S_OPT_START_WITH); val = T(boot_names[l.boot & 3]); break;
      case OPT_RESET: label = T(S_OPT_RESET); break;
    }
    const int off = opt_items[i] == OPT_CB && !have_cb; /* not available on this card */
    sw_text(SWF_UI, x + 24, ry + 9, 14, off ? C_FAINT : on ? C_WHITE : SW_ALPHA(C_TEXT, 0xD0), label);
    if (off) {
      sw_text_right(SWF_SMALL, x + w - 24, ry + 11, 12, C_FAINT, val);
    } else if (val[0]) {
      float vw = sw_text_width(SWF_SMALL, 12, val);
      if (on) {
        sw_text(SWF_SMALL, x + w - 24 - vw - 14, ry + 11, 12, C_ORANGE, "<");
        sw_text(SWF_SMALL, x + w - 22, ry + 11, 12, C_ORANGE, ">");
      }
      sw_text_right(SWF_SMALL, x + w - 24, ry + 11, 12, on ? C_WHITE : C_DIM, val);
    }
  }
  sw_text_wrap(SWF_SMALL, x + 20, y + h - 34, 11, C_FAINT,
               T(S_OPT_HELP), w - 40, 14, 2);
}

static void input_options(unsigned int btn, int pressed) {
  sw_game *g = G(detail_game);
  if (!g) { mode = MODE_TABS; return; }
  if (btn == UP && dir_pressed(btn) && opt_sel > 0) opt_sel--;
  if (btn == DOWN && dir_pressed(btn) && opt_sel < opt_count - 1) opt_sel++;
  if (btn == B && pressed) { mode = MODE_DETAIL; return; }
  int d = 0;
  if (btn == LEFT && pressed) d = -1;
  if ((btn == RIGHT || btn == A) && pressed) d = 1;
  if (!d) return;
  sw_launch l = sw_lib_launch_get(g);
  switch (opt_items[opt_sel]) {
    case OPT_PLAY: if (btn == A) begin_launch(g, detail_discs[detail_disc]); return;
    case OPT_CB:
      if (btn != A) return;
      if (!have_cb) {
        show_toast(T(S_ADD_CB_FIRST));
        return;
      }
      begin_launch_kind(g, detail_discs[detail_disc], KIND_CB);
      return;
    case OPT_REGION: l.region = (l.region + d + 4) % 4; break;
    case OPT_VIDEO: l.vga = !l.vga; break;
    case OPT_BOOT: l.boot = (l.boot + d + 4) % 4; break;
    case OPT_RESET:
      if (btn != A) return;
      l = sw_lib_launch_base(g); /* the System settings, with what Card Manager set for this game on top */
      l.region = SW_REGION_AUTO;
      show_toast(T(S_OPT_RESET_DONE));
      break;
  }
  sw_lib_launch_set(g, l);
  save_countdown = 180;
}

static int launch_is_custom(const sw_game *g) {
  const sw_launch l = sw_lib_launch_get(g), d = sw_lib_launch_base(g);
  return l.region != SW_REGION_AUTO || l.vga != d.vga || l.boot != d.boot || sw_lib_launch_from_pc(g);
}

/* ---------- VMU save manager ---------- */
#define VMU_MAX_DEV 8
#define VMU_ROWS 8
static maple_device_t *vmu_devs[VMU_MAX_DEV];
static int vmu_ndev, vmu_dev_sel;
static vmu_dir_t *vmu_dir;
static int vmu_nfiles, vmu_file_sel, vmu_top, vmu_free_blk, vmu_desc_next, vmu_confirm; /* confirm: 1 delete, 2 copy */
static int vmu_copy_to; /* index into vmu_devs of the card a copy goes to */
static char vmu_busy_msg[40]; /* drawn over the screen while a copy runs */
static char (*vmu_desc)[34];

static void vmu_load_device(void) {
  if (vmu_dir) { free(vmu_dir); vmu_dir = NULL; }
  vmu_nfiles = vmu_file_sel = vmu_top = vmu_desc_next = vmu_confirm = 0;
  vmu_free_blk = 0;
  if (vmu_dev_sel >= vmu_ndev) return;
  maple_device_t *dev = vmu_devs[vmu_dev_sel];
  vmu_dir_t *all = NULL;
  int n = 0;
  if (vmufs_readdir(dev, &all, &n) < 0 || !all) {
    vmu_free_blk = -1;
    return;
  }
  /* keep real files only */
  int k = 0;
  for (int i = 0; i < n; i++)
    if (all[i].filetype != 0) all[k++] = all[i];
  vmu_dir = all;
  vmu_nfiles = k;
  vmu_free_blk = vmufs_free_blocks(dev);
  if (!vmu_desc) vmu_desc = malloc(200 * sizeof(*vmu_desc));
  if (vmu_desc) memset(vmu_desc, 0, 200 * sizeof(*vmu_desc));
}

static void open_vmu_manager(void) {
  sw_lib_finish(); /* one user of the memory cards at a time */
  vmu_ndev = 0;
  maple_device_t *d;
  for (int i = 0; vmu_ndev < VMU_MAX_DEV && (d = maple_enum_type(i, MAPLE_FUNC_MEMCARD)); i++)
    vmu_devs[vmu_ndev++] = d;
  vmu_dev_sel = 0;
  vmu_load_device();
  mode = MODE_VMU;
}

static void vmu_name(const vmu_dir_t *e, char *out) {
  memcpy(out, e->filename, 12);
  out[12] = 0;
  for (int i = 11; i >= 0 && (out[i] == ' ' || out[i] == 0); i--) out[i] = 0;
}

/* read one save's description per frame so the screen opens instantly */
static void vmu_tick(void) {
  if (mode != MODE_VMU || !vmu_dir || !vmu_desc || vmu_desc_next >= vmu_nfiles || vmu_desc_next >= 200) return;
  if (sw_lib_busy()) return; /* a save is using the memory card */
  int i = vmu_desc_next++;
  void *buf = NULL;
  int size = 0;
  vmu_desc[i][0] = 1; /* tried */
  if (vmufs_read_dirent(vmu_devs[vmu_dev_sel], &vmu_dir[i], &buf, &size) < 0 || !buf) return;
  int off = vmu_dir[i].hdroff * 512;
  if (off + 48 <= size) {
    const unsigned char *h = (const unsigned char *)buf + off;
    char out[33];
    int n = 0, ascii = 0;
    for (int j = 0; j < 32; j++) {
      unsigned char c = h[16 + j];
      if (c >= 32 && c < 127) { out[n++] = c; ascii++; }
      else if (c == 0) break;
      else out[n++] = ' ';
    }
    out[n] = 0;
    while (n && out[n - 1] == ' ') out[--n] = 0;
    char *p = out;
    while (*p == ' ') p++;
    if (ascii >= 3) snprintf(vmu_desc[i] + 1, 33, "%s", p);
  }
  free(buf);
}

static void draw_vmu_manager(void) {
  show_logo_on_vmu();
  sw_text(SWF_HEAD, 32, 64, 20, C_WHITE, T(S_VMU_TITLE));
  if (vmu_ndev == 0) {
    sw_text_wrap(SWF_BODY, 32, 104, 15, C_DIM, T(S_VMU_NONE), 420, 20, 3);
    const char *foot[] = {T(S_FOOT_BACK)};
    draw_footer(foot, 1, NULL);
    return;
  }
  /* device chips */
  float x = 170;
  for (int i = 0; i < vmu_ndev; i++) {
    char n[8];
    snprintf(n, sizeof(n), "%c%d", 'A' + vmu_devs[i]->port, vmu_devs[i]->unit);
    int on = i == vmu_dev_sel;
    sw_rrect(x, 64, 40, 24, 6, on ? C_ORANGE : 0x24EEF1F7);
    sw_text_center(SWF_UI, x + 20, 68, 14, on ? 0xFF1A0F05 : C_TEXT, n);
    x += 48;
  }
  /* list */
  sw_rrect(32, 98, 380, VMU_ROWS * 40 + 12, 8, C_PANEL);
  if (vmu_free_blk < 0) {
    sw_text(SWF_BODY, 48, 116, 15, C_DIM, T(S_VMU_UNREADABLE));
  } else if (vmu_nfiles == 0) {
    sw_text(SWF_BODY, 48, 116, 15, C_DIM, T(S_VMU_EMPTY));
  }
  if (vmu_file_sel < vmu_top) vmu_top = vmu_file_sel;
  if (vmu_file_sel >= vmu_top + VMU_ROWS) vmu_top = vmu_file_sel - VMU_ROWS + 1;
  for (int r = 0; r < VMU_ROWS && vmu_top + r < vmu_nfiles; r++) {
    int i = vmu_top + r;
    float y = 104 + r * 40;
    int on = i == vmu_file_sel;
    if (on) {
      sw_rrect(38, y, 368, 36, 6, SW_ALPHA(C_ORANGE, 0x2E));
      sw_rect(38, y + 8, 3, 20, C_ORANGE);
    }
    char fname[13];
    vmu_name(&vmu_dir[i], fname);
    const char *desc = (vmu_desc && vmu_desc[i][0] && vmu_desc[i][1]) ? vmu_desc[i] + 1 : NULL;
    if (!strcmp(fname, "SWIRL.DAT")) desc = T(S_VMU_SWIRL_FILE);
    sw_text_clip(SWF_UI, 52, y + 3, 14, on ? C_WHITE : SW_ALPHA(C_TEXT, 0xD8), desc ? desc : fname, 280);
    sw_text(SWF_SMALL, 52, y + 20, 11, C_FAINT, fname);
    char b[16];
    snprintf(b, sizeof(b), vmu_dir[i].filesize == 1 ? T(S_ONE_BLOCK) : T(S_N_BLOCKS), vmu_dir[i].filesize);
    sw_text_right(SWF_SMALL, 396, y + 12, 12, on ? C_WHITE : C_DIM, b);
  }
  /* info card */
  float ix = 428;
  sw_rrect(ix, 98, 180, 150, 8, C_PANEL);
  sw_text(SWF_UI, ix + 14, 110, 14, C_WHITE, T(S_VMU_SPACE));
  if (vmu_free_blk >= 0) {
    int used = 0;
    for (int i = 0; i < vmu_nfiles; i++) used += vmu_dir[i].filesize;
    int total = used + vmu_free_blk;
    char b[32];
    snprintf(b, sizeof(b), "%d", vmu_free_blk);
    sw_text(SWF_TITLE, ix + 14, 132, 28, C_WHITE, b);
    sw_text(SWF_SMALL, ix + 14, 168, 12, C_DIM, T(S_VMU_BLOCKS_FREE));
    sw_rrect(ix + 14, 192, 152, 8, 4, 0x30EEF1F7);
    if (total > 0) sw_rrect(ix + 14, 192, 152.f * used / total, 8, 4, C_ORANGE);
    snprintf(b, sizeof(b), T(S_VMU_SUMMARY), vmu_nfiles, used);
    sw_text_clip(SWF_SMALL, ix + 14, 208, 11, C_FAINT, b, 152);
  }
  if (vmu_nfiles > 0 && vmu_file_sel < vmu_nfiles) {
    const vmu_dir_t *e = &vmu_dir[vmu_file_sel];
    sw_rrect(ix, 258, 180, 110, 8, C_PANEL);
    sw_text(SWF_UI, ix + 14, 270, 14, C_WHITE, T(S_VMU_SAVED_LABEL));
    char b[32];
#define BCD(v) (((v) >> 4) * 10 + ((v) & 15))
    snprintf(b, sizeof(b), "%02d/%02d/%02d%02d", BCD(e->timestamp.month), BCD(e->timestamp.day), BCD(e->timestamp.cent), BCD(e->timestamp.year));
    sw_text(SWF_BODY, ix + 14, 292, 15, C_TEXT, b);
    snprintf(b, sizeof(b), "%02d:%02d", BCD(e->timestamp.hour), BCD(e->timestamp.min));
    sw_text(SWF_SMALL, ix + 14, 314, 12, C_DIM, b);
    sw_text(SWF_SMALL, ix + 14, 338, 12, C_FAINT, e->filetype == 0xCC ? T(S_VMU_GAME) : T(S_VMU_SAVE_FILE));
#undef BCD
  }
  const char *foot[] = {T(S_FOOT_MEMORY_CARD), T(S_FOOT_COPY), T(S_FOOT_DELETE), T(S_FOOT_BACK)};
  draw_footer(foot, 4, NULL);

  if (vmu_busy_msg[0]) {
    sw_rect(0, 0, 640, 480, 0x9005070D);
    sw_rrect(150, 200, 340, 80, 12, 0xF80C1222);
    sw_text_center(SWF_HEAD, 320, 228, 18, C_WHITE, vmu_busy_msg);
    return;
  }
  if (vmu_confirm == 2 && vmu_file_sel < vmu_nfiles && vmu_copy_to < vmu_ndev) {
    char fname[13];
    vmu_name(&vmu_dir[vmu_file_sel], fname);
    const vmu_dir_t *e = &vmu_dir[vmu_file_sel];
    maple_device_t *to = vmu_devs[vmu_copy_to];
    sw_rect(0, 0, 640, 480, 0x9005070D);
    sw_rrect(150, 150, 340, 180, 12, 0xF80C1222);
    sw_text(SWF_HEAD, 170, 166, 18, C_WHITE, T(S_COPY_TITLE));
    const char *desc = (vmu_desc && vmu_desc[vmu_file_sel][1]) ? vmu_desc[vmu_file_sel] + 1 : fname;
    sw_text_clip(SWF_BODY, 170, 196, 15, C_DIM, desc, 300);
    char line[64];
    const int free_to = vmufs_free_blocks(to);
    snprintf(line, sizeof(line), T(S_COPY_TARGET), 'A' + to->port, to->unit, free_to);
    sw_text(SWF_UI, 170, 222, 14, C_TEXT, line);
    const char *note = NULL;
    int replaces = 0; /* the only note that still allows the copy */
    if (e->copyprotect == 0xFF) note = T(S_COPY_PROTECTED);
    else if (free_to < e->filesize) note = T(S_COPY_NO_ROOM);
    else {
      char path[32];
      snprintf(path, sizeof(path), "/vmu/%c%d/%s", 'a' + to->port, to->unit, fname);
      file_t f = fs_open(path, O_RDONLY | O_META);
      if (f != FILEHND_INVALID) {
        fs_close(f);
        note = T(S_COPY_REPLACES);
        replaces = 1;
      }
    }
    sw_text(SWF_SMALL, 170, 246, 12, replaces ? C_DIM : C_FAINT, note ? note : T(S_COPY_KEEPS));
    float bx = 170;
    if (!note || replaces) bx += draw_button_hint(bx, 288, C_BTN_A, "A", T(S_COPY), C_TEXT);
    draw_button_hint(bx, 288, C_BTN_B, "B", T(S_CANCEL), C_TEXT);
  }
  if (vmu_confirm == 1 && vmu_file_sel < vmu_nfiles) {
    char fname[13];
    vmu_name(&vmu_dir[vmu_file_sel], fname);
    sw_rect(0, 0, 640, 480, 0x9005070D);
    sw_rrect(150, 170, 340, 140, 12, 0xF80C1222);
    sw_text(SWF_HEAD, 170, 186, 18, C_WHITE, T(S_DELETE_ASK));
    const char *desc = (vmu_desc && vmu_desc[vmu_file_sel][1]) ? vmu_desc[vmu_file_sel] + 1 : fname;
    sw_text_clip(SWF_BODY, 170, 216, 15, C_DIM, desc, 300);
    sw_text(SWF_SMALL, 170, 238, 12, C_FAINT, T(S_DELETE_WARN));
    float bx = 170;
    bx += draw_button_hint(bx, 272, C_BTN_A, "A", T(S_DELETE), C_TEXT);
    draw_button_hint(bx, 272, C_BTN_B, "B", T(S_KEEP), C_TEXT);
  }
}

/* copies the chosen save to vmu_devs[vmu_copy_to]: read whole, written under the same name (a VMU game stays
   a VMU game), read back and compared. The screen says what it is doing; the copy takes a second or two per
   100 blocks on a real VMU. */
static void vmu_copy_now(void) {
  const vmu_dir_t *e = &vmu_dir[vmu_file_sel];
  maple_device_t *from = vmu_devs[vmu_dev_sel], *to = vmu_devs[vmu_copy_to];
  char fname[13];
  vmu_name(e, fname);
  if (e->copyprotect == 0xFF) { show_toast(T(S_COPY_PROTECTED_TOAST)); return; }
  if (vmufs_free_blocks(to) < e->filesize) { show_toast(T(S_COPY_NO_ROOM_TOAST)); return; }
  snprintf(vmu_busy_msg, sizeof(vmu_busy_msg), T(S_COPYING_TO), 'A' + to->port, to->unit);
  idle_frame();
  sw_lib_finish(); /* one user of the memory cards at a time */
  void *buf = NULL;
  int size = 0;
  const char *result = NULL;
  if (vmufs_read_dirent(from, (vmu_dir_t *)e, &buf, &size) < 0 || !buf || size <= 0) {
    result = T(S_COPY_READ_FAIL);
  } else {
    const int flags = VMUFS_OVERWRITE | (e->filetype == 0xCC ? VMUFS_VMUGAME : 0);
    if (vmufs_write(to, fname, buf, size, flags) < 0) {
      result = T(S_COPY_WRITE_FAIL);
    } else {
      void *back = NULL;
      int back_size = 0;
      vmu_dir_t ent;
      memset(&ent, 0, sizeof(ent));
      vmu_dir_t *dir = NULL;
      int n = 0, found = 0;
      if (vmufs_readdir(to, &dir, &n) == 0 && dir) {
        for (int i = 0; i < n && !found; i++) {
          char nm[13];
          vmu_name(&dir[i], nm);
          if (dir[i].filetype && !strcmp(nm, fname)) { ent = dir[i]; found = 1; }
        }
        free(dir);
      }
      if (!found || vmufs_read_dirent(to, &ent, &back, &back_size) < 0 || !back || back_size < size ||
          memcmp(back, buf, size) != 0)
        result = T(S_COPY_VERIFY_FAIL);
      free(back);
    }
  }
  free(buf);
  sw_trace("VMU saves: copied %s from %c%d to %c%d: %s", fname, 'A' + from->port, from->unit, 'A' + to->port, to->unit,
           result ? result : "OK");
  vmu_busy_msg[0] = 0;
  show_toast(result ? result : T(S_COPIED));
}

static void input_vmu(unsigned int btn, int pressed) {
  if (vmu_confirm == 2) {
    if ((btn == LEFT || btn == RIGHT || btn == TRIG_L || btn == TRIG_R) && pressed && vmu_ndev > 1) {
      const int d = (btn == LEFT || btn == TRIG_L) ? -1 : 1;
      do vmu_copy_to = (vmu_copy_to + d + vmu_ndev) % vmu_ndev; while (vmu_copy_to == vmu_dev_sel);
    }
    if (btn == A && pressed && vmu_file_sel < vmu_nfiles && vmu_copy_to != vmu_dev_sel) {
      vmu_confirm = 0;
      vmu_copy_now();
      return;
    }
    if (btn == B && pressed) vmu_confirm = 0;
    return;
  }
  if (vmu_confirm) {
    if (btn == A && pressed && vmu_file_sel < vmu_nfiles) {
      char fname[13];
      vmu_name(&vmu_dir[vmu_file_sel], fname);
      sw_lib_finish();
      int r = vmufs_delete(vmu_devs[vmu_dev_sel], fname);
      show_toast(r == 0 ? T(S_DELETED) : T(S_DELETE_FAIL));
      int keep = vmu_file_sel;
      vmu_load_device();
      vmu_file_sel = keep < vmu_nfiles ? keep : (vmu_nfiles ? vmu_nfiles - 1 : 0);
    }
    if ((btn == A || btn == B) && pressed) vmu_confirm = 0;
    return;
  }
  if (btn == UP && dir_pressed(btn) && vmu_file_sel > 0) vmu_file_sel--;
  if (btn == DOWN && dir_pressed(btn) && vmu_file_sel < vmu_nfiles - 1) vmu_file_sel++;
  if ((btn == TRIG_L || btn == LEFT) && pressed && vmu_dev_sel > 0) { vmu_dev_sel--; vmu_load_device(); }
  if ((btn == TRIG_R || btn == RIGHT) && pressed && vmu_dev_sel < vmu_ndev - 1) { vmu_dev_sel++; vmu_load_device(); }
  if (btn == X && pressed && vmu_nfiles > 0) vmu_confirm = 1;
  if (btn == Y && pressed && vmu_nfiles > 0) {
    if (vmu_ndev < 2) { show_toast(T(S_COPY_NEED_SECOND)); return; }
    vmu_copy_to = vmu_dev_sel == 0 ? 1 : 0;
    vmu_confirm = 2;
  }
  if (btn == B && pressed) {
    mode = MODE_TABS;
    if (vmu_dir) { free(vmu_dir); vmu_dir = NULL; }
  }
}

/* ---------- screenshots ---------- */
static void load_shots(const sw_game *g) {
  if (shot_game == (int)g->key) return;
  shot_game = (int)g->key;
  shot_count = 0;
  if (!have_shot_dat) return;
  if (!shot_buf) shot_buf = memalign(32, SHOT_CHUNK);
  if (!shot_buf) return;
  if (!DAT_read_file_by_ID(&shot_dat, g->item->product, shot_buf)) return;
  for (int i = 0; i < 2; i++) {
    const uint8_t *pvr = shot_buf + i * SHOT_PVR_BYTES;
    if (memcmp(pvr, "GBIX", 4) || memcmp(pvr + 16, "PVRT", 4)) break;
    if (!shot_img[i].texture) shot_img[i].texture = pvr_mem_malloc(256 * 256 * 2);
    if (!shot_img[i].texture) continue;
    pvr_txr_load(pvr + 32, shot_img[i].texture, 256 * 256 * 2);
    shot_img[i].width = shot_img[i].height = 256;
    shot_img[i].format = PVR_TXRFMT_RGB565 | PVR_TXRFMT_TWIDDLED;
    shot_count = i + 1;
  }
}

/* ---------- controller test ---------- */
static void draw_padtest(void) {
  sw_rrect(120, 90, 400, 300, 12, 0xF00C1222);
  sw_text_center(SWF_HEAD, 320, 106, 20, C_WHITE, T(S_PAD_TITLE));
  maple_device_t *dev = maple_enum_type(0, MAPLE_FUNC_CONTROLLER);
  cont_state_t *st = dev ? (cont_state_t *)maple_dev_status(dev) : NULL;
  if (!st) {
    sw_text_center(SWF_BODY, 320, 200, 15, C_DIM, T(S_PAD_NONE));
    return;
  }
  struct { uint32_t mask; const char *name; uint32_t col; float x, y; } btn[] = {
      {CONT_A, "A", C_BTN_A, 420, 230}, {CONT_B, "B", C_BTN_B, 450, 200}, {CONT_X, "X", C_BTN_X, 390, 200},
      {CONT_Y, "Y", C_BTN_Y, 420, 170}, {CONT_START, T(S_PAD_START), C_ORANGE, 320, 250},
      {CONT_DPAD_UP, "", C_TEXT, 220, 170}, {CONT_DPAD_DOWN, "", C_TEXT, 220, 230},
      {CONT_DPAD_LEFT, "", C_TEXT, 190, 200}, {CONT_DPAD_RIGHT, "", C_TEXT, 250, 200}};
  for (unsigned i = 0; i < sizeof(btn) / sizeof(btn[0]); i++) {
    int on = st->buttons & btn[i].mask;
    sw_circle(btn[i].x, btn[i].y, 14, on ? btn[i].col : 0x30EEF1F7);
    if (btn[i].name[0])
      sw_text_center(SWF_SMALL, btn[i].x, btn[i].y - 7, 12, C_WHITE, btn[i].name);
  }
  float lt = st->ltrig / 255.f, rt = st->rtrig / 255.f;
  sw_rrect(160, 290, 120, 10, 5, 0x30EEF1F7);
  sw_rrect(160, 290, 120 * lt, 10, 5, C_ORANGE);
  sw_rrect(360, 290, 120, 10, 5, 0x30EEF1F7);
  sw_rrect(360, 290, 120 * rt, 10, 5, C_ORANGE);
  sw_text(SWF_SMALL, 160, 306, 12, C_DIM, T(S_PAD_L));
  sw_text(SWF_SMALL, 360, 306, 12, C_DIM, T(S_PAD_R));
  sw_circle(320, 190, 30, 0x20EEF1F7);
  sw_circle(320 + st->joyx / 128.f * 22, 190 + st->joyy / 128.f * 22, 9, C_ORANGE);
  sw_text_center(SWF_SMALL, 320, 360, 12, C_DIM, T(S_PAD_LEAVE));
}

/* ---------- diagnostics ---------- */
/* The warnings collected since power on, in plain words, and the whole report as QR codes on A (the same
   screen a crash shows, with reason "Diagnostics"), so "my settings do not save" can come with a code. */
static int diag_top;
#define DIAG_ROWS 6

static void draw_diag(void) {
  sw_rrect(60, 56, 520, 356, 12, 0xF00C1222);
  sw_text(SWF_HEAD, 84, 72, 20, C_WHITE, T(S_DIAG_TITLE));
  char vb[48];
  snprintf(vb, sizeof(vb), "SWIRL %s, build %s", SWIRL_VERSION, sw_build_id());
  sw_text_right(SWF_SMALL, 556, 78, 12, C_DIM, vb);
  const int n = sw_warn_count();
  if (!n) {
    sw_text(SWF_BODY, 84, 112, 15, C_TEXT, T(S_DIAG_EMPTY));
    sw_text_wrap(SWF_SMALL, 84, 140, 12, C_DIM,
                 T(S_DIAG_HELP),
                 470, 16, 4);
  } else {
    if (diag_top > n - DIAG_ROWS) diag_top = n - DIAG_ROWS;
    if (diag_top < 0) diag_top = 0;
    for (int r = 0; r < DIAG_ROWS && diag_top + r < n; r++) {
      int code = 0, count = 0;
      const char *detail = "";
      sw_warn_get(diag_top + r, &code, &count, &detail);
      const float y = 104 + r * 44;
      char cb[8];
      snprintf(cb, sizeof(cb), "W%02d", code);
      sw_text(SWF_UI, 84, y, 14, C_ORANGE, cb);
      sw_text_clip(SWF_UI, 128, y, 14, C_WHITE, sw_code_words(code), 340);
      if (count > 1) {
        char nb[12];
        snprintf(nb, sizeof(nb), "x%d", count);
        sw_text_right(SWF_SMALL, 556, y + 2, 12, C_DIM, nb);
      }
      sw_text_clip(SWF_SMALL, 128, y + 20, 11, C_DIM, detail, 428);
    }
    if (n > DIAG_ROWS) {
      char more[32];
      snprintf(more, sizeof(more), T(S_RANGE_OF), diag_top + 1, diag_top + DIAG_ROWS < n ? diag_top + DIAG_ROWS : n, n);
      sw_text_right(SWF_SMALL, 556, 340, 11, C_DIM, more);
    }
  }
  sw_text_wrap(SWF_SMALL, 84, 356, 11, C_DIM,
               T(S_DIAG_QR_HELP),
               470, 14, 2);
  sw_text(SWF_SMALL, 84, 392, 12, C_TEXT, T(S_FOOT_SCROLL));
  sw_text(SWF_SMALL, 230, 392, 12, C_TEXT, T(S_FOOT_QR));
  sw_text_right(SWF_SMALL, 556, 392, 12, C_TEXT, T(S_FOOT_BACK));
}

static void input_diag(unsigned int btn, int pressed) {
  if (btn == UP && dir_pressed(btn) && diag_top > 0) diag_top--;
  if (btn == DOWN && dir_pressed(btn) && diag_top + DIAG_ROWS < sw_warn_count()) diag_top++;
  if (btn == B && pressed) mode = MODE_TABS;
  if (btn == A && pressed) {
    /* the report screen writes the picture itself and waits on the buttons: nothing of the menu runs meanwhile */
    sw_lib_finish();
    sw_audio_shutdown();
    sw_report_show(SW_REPORT_USER);
    sw_audio_init();
    prev_btn = B; /* the B that closed the report is not a press here */
  }
}

/* X held at power on: the boot log as QR codes, once the menu is up (main.c) */
void ui_swirl_boot_log(void) {
  sw_audio_shutdown();
  sw_report_show(SW_REPORT_BOOT);
  sw_audio_init();
}

/* ---------- input ---------- */
static int dir_pressed(unsigned int btn) {
  /* initial press, then auto repeat after 16 frames every 4 frames */
  if (btn != prev_btn)
    return 1;
  return hold_frames >= 16 && ((hold_frames - 16) % 4 == 0);
}

static void change_tab(int d) {
  tab = (tab + d + TAB_COUNT) % TAB_COUNT;
  tab_anim = 0.f;
  if (tab == TAB_HOME) build_home();
  if (tab == TAB_COLLECTIONS) build_collection();
  if (tab == TAB_SYSTEM) {
    openmenu_settings *s = settings_get();
    sys_style = 0;
    for (int i = 0; i < 4; i++)
      if (style_values[i] == (int)s->ui) sys_style = i;
  }
}

static void toggle_fav(const sw_game *g) {
  sw_lib_toggle_fav(g);
  sw_audio_sfx(SW_SFX_FAV);
  show_toast(sw_lib_is_fav(g) ? T(S_ADDED_FAV) : T(S_REMOVED_FAV));
  save_countdown = 180;
  if (sw_prefs_home(sw_lib_prefs()) == SW_HOME_FAVORITES) build_home(); /* Home is the favorites: keep it in step */
}

static void play_game(int game_idx, int ret_mode) {
  sw_game *g = G(game_idx);
  if (!g) return;
  if (g->discs > 1) {
    open_detail(game_idx, ret_mode);
    return;
  }
  begin_launch(g, g->item);
}

static void keyboard_jump(void) {
  static char typed[8];
  static int typed_len, typed_timer;
  maple_device_t *kbd = maple_enum_type(0, MAPLE_FUNC_KEYBOARD);
  if (typed_timer > 0 && --typed_timer == 0)
    typed_len = 0;
  if (!kbd)
    return;
  int k;
  while ((k = kbd_queue_pop(kbd, true)) != KBD_QUEUE_END) {
    if (k < 32 || k > 126 || typed_len >= 7) continue;
    typed[typed_len++] = toupper(k);
    typed[typed_len] = 0;
    typed_timer = 60;
    int *list = tab == TAB_LIBRARY ? lib_list : home_list;
    int len = tab == TAB_LIBRARY ? lib_len : home_len;
    for (int i = 0; i < len; i++) {
      if (!strncasecmp(G(list[i])->item->name, typed, typed_len)) {
        if (tab == TAB_LIBRARY) lib_sel = i;
        else home_sel = i;
        idle_frames = 0;
        break;
      }
    }
  }
}

#define HOME_SKIP 5
/* going round the end of Home's row: the row jumps there instead of sweeping through every cover between */
static void home_wrap(int to) {
  home_sel = to;
  float target = home_sel - 1;
  if (target > home_len - 6) target = home_len - 6 > 0 ? home_len - 6 : 0;
  if (target < 0) target = 0;
  home_scroll = target;
}

static void input_tabs(unsigned int btn, int pressed) {
  if (btn == TRIG_L && pressed) { change_tab(-1); return; }
  if (btn == TRIG_R && pressed) { change_tab(1); return; }
  if (btn == START && pressed && tab != TAB_SYSTEM) { tab = TAB_SYSTEM; change_tab(0); return; }

  switch (tab) {
    case TAB_HOME:
      if (home_len <= 0) break;
      /* the row loops (2.18): a fresh press at either end goes round, a held direction stops there */
      if (btn == LEFT && dir_pressed(btn)) {
        if (home_sel > 0) home_sel--;
        else if (pressed && home_len > 1) home_wrap(home_len - 1);
      }
      if (btn == RIGHT && dir_pressed(btn)) {
        if (home_sel < home_len - 1) home_sel++;
        else if (pressed && home_len > 1) home_wrap(0);
      }
      if (sw_lib_prefs()->opts5 & SW_OPT5_HOME_SKIP) {
        /* System > Home up and down: Skip 5 games */
        if (btn == UP && dir_pressed(btn)) {
          if (home_sel > 0) home_sel = home_sel >= HOME_SKIP ? home_sel - HOME_SKIP : 0;
          else if (pressed && home_len > 1) home_wrap(home_len - 1);
        }
        if (btn == DOWN && dir_pressed(btn)) {
          if (home_sel < home_len - 1) home_sel = home_sel + HOME_SKIP < home_len ? home_sel + HOME_SKIP : home_len - 1;
          else if (pressed && home_len > 1) home_wrap(0);
        }
      } else {
        if (btn == UP && pressed) { tab = TAB_LIBRARY; change_tab(0); lib_sel = 0; }
        if (btn == DOWN && pressed && !surprise_frames) surprise_me();
      }
      if (btn == A && pressed) play_game(home_list[home_sel], MODE_TABS);
      if (btn == X && pressed) open_detail(home_list[home_sel], MODE_TABS);
      if (btn == Y && pressed) toggle_fav(G(home_list[home_sel]));
      break;
    case TAB_LIBRARY:
      if (lib_len <= 0) break;
      if (btn == LEFT && dir_pressed(btn) && lib_sel > 0) lib_sel--;
      if (btn == RIGHT && dir_pressed(btn) && lib_sel < lib_len - 1) lib_sel++;
      if (btn == UP && dir_pressed(btn) && lib_sel - LIB_COLS >= 0) lib_sel -= LIB_COLS;
      if (btn == DOWN && dir_pressed(btn)) {
        if (lib_sel + LIB_COLS < lib_len) lib_sel += LIB_COLS;
        else if ((lib_sel / LIB_COLS) < (lib_len - 1) / LIB_COLS) lib_sel = lib_len - 1;
      }
      if (btn == A && pressed) open_detail(lib_list[lib_sel], MODE_TABS);
      if (btn == Y && pressed) toggle_fav(G(lib_list[lib_sel]));
      if (btn == X && pressed) {
        int keep = lib_list[lib_sel];
        lib_sort = (lib_sort + 1) % SW_SORT_COUNT;
        sw_lib_prefs()->sort = lib_sort;
        sw_lib_mark_dirty(); /* kept in SWIRL.DAT like the other settings */
        save_countdown = 180;
        build_library();
        for (int i = 0; i < lib_len; i++)
          if (lib_list[i] == keep) lib_sel = i;
        show_toast(T(sort_names[lib_sort]));
      }
      if (btn == B && pressed) { tab = TAB_HOME; change_tab(0); }
      break;
    case TAB_COLLECTIONS:
      if (!col_focus_grid) {
        if (btn == UP && dir_pressed(btn) && col_sel > 0) { col_sel--; col_game_sel = 0; col_top_row = 0; build_collection(); }
        if (btn == DOWN && dir_pressed(btn) && col_sel < num_cols - 1) { col_sel++; col_game_sel = 0; col_top_row = 0; build_collection(); }
        if ((btn == RIGHT || btn == A) && pressed && col_len > 0) col_focus_grid = 1;
        if (btn == B && pressed) { tab = TAB_HOME; change_tab(0); }
      } else {
        if (btn == LEFT && dir_pressed(btn)) {
          if (col_game_sel % COL_GRID_COLS == 0) col_focus_grid = 0;
          else col_game_sel--;
        }
        if (btn == RIGHT && dir_pressed(btn) && col_game_sel < col_len - 1) col_game_sel++;
        if (btn == UP && dir_pressed(btn) && col_game_sel - COL_GRID_COLS >= 0) col_game_sel -= COL_GRID_COLS;
        if (btn == DOWN && dir_pressed(btn) && col_game_sel + COL_GRID_COLS < col_len) col_game_sel += COL_GRID_COLS;
        if (btn == A && pressed) open_detail(col_list[col_game_sel], MODE_TABS);
        if (btn == Y && pressed) {
          toggle_fav(G(col_list[col_game_sel]));
          int keep = col_list[col_game_sel];
          build_collection();
          if (col_len == 0) col_focus_grid = 0;
          for (int i = 0; i < col_len; i++)
            if (col_list[i] == keep) col_game_sel = i;
        }
        if (btn == B && pressed) col_focus_grid = 0;
      }
      break;
    case TAB_SYSTEM: {
      sw_prefs *p = sw_lib_prefs();
      openmenu_settings *s = settings_get();
      sys_build_rows();
      const int was_sel = sys_sel;
      if (btn == UP && dir_pressed(btn) && sys_sel > 0) sys_sel--;
      if (btn == DOWN && dir_pressed(btn) && sys_sel < sys_nrows - 1) sys_sel++;
      const int row = sys_rows[sys_sel];
      if (sys_rows[was_sel] == SYS_STYLE && row != SYS_STYLE) {
        /* a style picked but not switched to with A is dropped: the row shows the style in use again */
        for (int i = 0; i < 4; i++)
          if (style_values[i] == (int)s->ui) sys_style = i;
      }
      int d = 0;
      if (btn == LEFT && dir_pressed(btn)) d = -1;
      if ((btn == RIGHT && dir_pressed(btn)) || (btn == A && pressed)) d = 1;
      if (d) {
        int changed_pref = 1;
        switch (row) {
          case SYS_STYLE:
            changed_pref = 0;
            if (btn == A) {
              if (style_values[sys_style] != UI_SWIRL && !settings_style_ready(style_values[sys_style])) {
                /* the Classic styles need openMenu's theme files; starting one without them stops the console */
                show_toast(T(S_HINT_UPDATE_FIRST));
              } else if (style_values[sys_style] != UI_SWIRL) {
                s->ui = style_values[sys_style];
                sw_audio_shutdown(); /* before the VMU writes */
                sw_lib_settings_dirty();
                save_countdown = 0;
                saving_now = 1;
                const int r = sw_lib_save(); /* one save for both files, finished before the new style touches the VMU */
                /* keep "Saving..." up for 2 s more, then show the outcome for a moment before the new style starts */
                save_hold = 120;
                while (save_hold > 0) { idle_frame(); save_hold--; }
                saving_now = 0;
                snprintf(save_msg, sizeof(save_msg), "%s", r == 0 ? T(S_SAVED_TO_VMU) : r == -2 ? T(S_NOT_SAVED_NO_VMU) : r == -8 ? T(S_NOT_SAVED_NO_SPACE) : T(S_NOT_SAVED_CHECK));
                save_msg_kind = r == 0 ? SW_VMU_SAVED : (r == -2 || r == -8) ? SW_VMU_NO_SPACE : SW_VMU_CHECK;
                save_msg_frames = 60;
                while (save_msg_frames > 0) { idle_frame(); save_msg_frames--; }
                sw_vmu_shutdown(); /* the Classic styles draw their own VMU screen */
                reload_ui();
                return;
              }
            } else
              sys_style = (sys_style + d + 4) % 4;
            break;
          case SYS_ACCENT: {
            uint32_t sc;
            if (sw_bd_season_accent(&sc)) { show_toast(T(S_HINT_NOT_SEASONAL)); changed_pref = 0; break; }
            p->accent = (p->accent + d + NUM_ACCENTS) % NUM_ACCENTS;
            break;
          }
          case SYS_BACKDROP:
            backdrop_set(p, backdrop_index(p) + d);
            sw_bd_apply(p);
            if (sw_bd_picture_failed()) show_toast(T(S_HINT_PIC_DAMAGED));
            break;
          case SYS_MOTION:
            p->motion_off = !p->motion_off;
            show_toast(p->motion_off ? T(S_HINT_MOTION_OFF) : T(S_HINT_MOTION_ON));
            break;
          case SYS_PIC_DIM: p->pic_dim = (uint8_t)((p->pic_dim + d + 11) % 11); break;
          case SYS_LOGO:
            if (!logo_sheet) { show_toast(have_logo ? T(S_HINT_LOGO_UPDATE) : T(S_HINT_LOGO_NONE)); changed_pref = 0; break; }
            p->logo = (uint8_t)((p->logo + d + SW_LOGO_COUNT) % SW_LOGO_COUNT);
            if (p->logo == SW_LOGO_RED && !logo_red) { /* no red band on this card's sheet: skip it, and say why */
              p->logo = (uint8_t)((p->logo + d + SW_LOGO_COUNT) % SW_LOGO_COUNT);
              show_toast(T(S_HINT_LOGO_RED));
            }
            break;
          case SYS_QUALITY:
            p->quality = !p->quality;
            show_toast(T(S_HINT_NEXT_START));
            break;
          case SYS_MUSIC:
            if (!sw_audio_has_music()) { show_toast(T(S_HINT_ADD_MUSIC)); changed_pref = 0; break; }
            p->music = !p->music;
            break;
          case SYS_MUSIC_VOL: p->music_vol = (uint8_t)((p->music_vol + d + 11) % 11); break;
          case SYS_SFX: p->sfx = !p->sfx; break;
          case SYS_SFX_VOL: p->sfx_vol = (uint8_t)((p->sfx_vol + d + 11) % 11); break;
          case SYS_RESUME: p->resume = !p->resume; break;
          case SYS_HOME_SORT:
            sw_prefs_set_home_sort(p, (sw_prefs_home_sort(p) + d + SW_SORT_COUNT) % SW_SORT_COUNT);
            home_sel = 0;
            build_home();
            break;
          case SYS_HOME_SKIP: p->opts5 ^= SW_OPT5_HOME_SKIP; break;
          case SYS_LOGO_PLATE:
            if (!logo_bare_ok) { show_toast(T(S_HINT_LOGO_BARE)); changed_pref = 0; break; }
            p->opts5 ^= SW_OPT5_LOGO_BARE;
            break;
          case SYS_HOME:
            sw_prefs_set_home(p, (sw_prefs_home(p) + d + SW_HOME_COUNT) % SW_HOME_COUNT);
            home_sel = 0;
            build_home();
            if (home_kind != sw_prefs_home(p)) show_toast(sw_prefs_home(p) == SW_HOME_FAVORITES ? T(S_HINT_HOME_NO_FAVS) : T(S_HINT_HOME_NO_RECENT));
            break;
          case SYS_REFRESH:
            p->opts5 ^= SW_OPT5_PAL50;
            show_toast(sw_prefs_pal50(p) ? T(S_HINT_REFRESH_50) : T(S_HINT_NEXT_START));
            break;
          case SYS_CLOCK: p->clock24 = !p->clock24; break;
          case SYS_LANGUAGE:
            p->lang = (uint8_t)((p->lang + d + SW_LANG_COUNT) % SW_LANG_COUNT);
            sw_lang_select(p->lang);
            rebuild_all(); /* the built in collection names */
            show_toast(sw_lang_available(p->lang) || p->lang == SW_LANG_AUTO ? T(S_HINT_LANGUAGE) : T(S_HINT_LANG_MISSING));
            break;
          case SYS_RUMBLE: p->rumble = !p->rumble; if (p->rumble) rumble(); break;
          case SYS_START:
            p->start = (uint8_t)((p->start + d + SW_START_COUNT) % SW_START_COUNT);
            show_toast(p->start == SW_START_BOTH ? T(S_HINT_START_WITH) : T(S_HINT_GAME_START_WINS));
            break;
          case SYS_VIDEO:
            p->video = !p->video;
            show_toast(T(S_HINT_GAME_VIDEO_WINS));
            break;
          case SYS_BEEP:
            s->beep = s->beep == BEEP_ON ? BEEP_OFF : BEEP_ON;
            changed_pref = 0;
            sw_lib_settings_dirty(); /* kept in openMenu's settings file; saved with the rest */
            save_countdown = 180;
            break;
          case SYS_GAMEID: p->gameid_off = !p->gameid_off; break;
          case SYS_ATTRACT: p->attract = !p->attract; break;
          case SYS_SAVER_STYLE: p->saver_style = (uint8_t)((p->saver_style + d + SAVER_COUNT) % SAVER_COUNT); break;
          case SYS_SAVER_TIME: p->saver_min = (uint8_t)((p->saver_min - 1 + d + 30) % 30 + 1); break;
          case SYS_SAVER_TEST:
            changed_pref = 0;
            if (btn == A) saver_start();
            break;
          case SYS_VMU:
            changed_pref = 0;
            if (btn == A) open_vmu_manager();
            break;
          case SYS_SAVE:
            changed_pref = 0;
            if (btn == A) {
              sw_lib_mark_dirty();
              sw_lib_settings_dirty();
              save_tries = 0;
              save_countdown = 0;
              sw_lib_save_async(); /* the banner shows its progress */
            }
            break;
          case SYS_PADTEST:
            changed_pref = 0;
            if (btn == A) mode = MODE_PADTEST;
            break;
          case SYS_DIAG:
            changed_pref = 0;
            if (btn == A) { mode = MODE_DIAG; diag_top = 0; }
            break;
          case SYS_BIOS:
            changed_pref = 0;
            if (btn == A) {
              sw_audio_shutdown();
              save_countdown = 0;
              saving_now = 1;
              sw_lib_save();
              save_hold = 120;
              while (save_hold > 0) { idle_frame(); save_hold--; }
              sw_vmu_shutdown();
              sw_trace("leaving for the BIOS");
              sw_watchdog_expect(60000);
              arch_menu();
            }
            break;
        }
        if (changed_pref) {
          sw_lib_mark_dirty();
          save_countdown = 180;
          apply_theme();
          if (row == SYS_SFX_VOL || row == SYS_SFX) sw_audio_sfx(SW_SFX_SELECT);
        }
      }
      if (btn == B && pressed) { tab = TAB_HOME; change_tab(0); }
    } break;
  }
}

static void input_detail(unsigned int btn, int pressed) {
  sw_game *g = G(detail_game);
  if (!g) { mode = MODE_TABS; return; }
  if (btn == LEFT && dir_pressed(btn) && detail_disc > 0) detail_disc--;
  if (btn == RIGHT && dir_pressed(btn) && detail_disc < detail_num_discs - 1) detail_disc++;
  if (btn == A && pressed) begin_launch(g, detail_discs[detail_disc]);
  if (btn == X && pressed) open_options();
  if (btn == Y && pressed) toggle_fav(g);
  if (btn == B && pressed) {
    mode = MODE_TABS;
    tab_anim = 0.f;
    if (tab == TAB_COLLECTIONS) build_collection();
  }
}

/* ---------- UI entry points ---------- */
void ui_swirl_settings_changed(void) {
  lib_sort = sw_lib_prefs()->sort % SW_SORT_COUNT;
  apply_theme();
  rebuild_all();
  if (settings_take_dirty()) sw_lib_settings_dirty();
  if (sw_lib_dirty() && save_countdown <= 0) save_countdown = 180; /* an older file taken in is written back */
  show_toast(T(S_CARD_BACK));
}

void ui_swirl_save_settings_soon(void) {
  sw_lib_settings_dirty();
  if (save_countdown <= 0) save_countdown = 180;
}

void ui_swirl_leave(void) {
  sw_lib_finish();
  sw_audio_shutdown();
  sw_vmu_shutdown();
}

/* drawing frames while a save finishes (see sw_lib_finish): pictures only, no timers or saves */
static int waiting_for_save;
void main_draw_frame(void);
static void idle_frame(void) {
  waiting_for_save = 1;
  main_draw_frame();
  waiting_for_save = 0;
}

FUNCTION(UI_NAME, init) {
  sw_trace("SWIRL: pictures");
  texman_clear();
  unsigned int t = texman_create();
  draw_load_texture_buffer("EMPTY.PVR", &img_empty_boxart, texman_get_tex_data(t));
  texman_reserve_memory(img_empty_boxart.width, img_empty_boxart.height, 2);

  /* the Sega Dreamcast logo for the header, from openMenu's USA theme picture (Card Manager adds it to
     menu discs that lack it). Checked by opening the file, because EMPTY.PVR may be missing too. */
  have_logo = 0;
  logo_sheet = 0;
  /* Card Manager's 32 KB logo sheet first (2.15 cards): a European console takes the blue band, any other the
     orange one. Without it, the 512 KB theme picture the logo was always cut from. */
  file_t lf = fs_open("/cd/HDRLOGO.PVR", O_RDONLY);
  logo_red = 0;
  if (lf != FILEHND_INVALID) {
    /* the sheet's last texel (the far corner, never drawn) says which sheet this is: white on the two band
       sheet of 2.15 to 2.17, 0xFFFD on the three band sheet with the red logo */
    uint8_t mark[2] = {0xFF, 0xFF};
    if (fs_seek(lf, -2, SEEK_END) >= 0 && fs_read(lf, mark, 2) == 2) logo_red = mark[0] == 0xFD && mark[1] == 0xFF;
    fs_close(lf);
    t = texman_create();
    draw_load_texture_buffer("HDRLOGO.PVR", &img_logo_src, texman_get_tex_data(t));
    have_logo = img_logo_src.texture && img_logo_src.width >= 128 && img_logo_src.height >= 64;
    if (have_logo) {
      texman_reserve_memory(img_logo_src.width, img_logo_src.height, 2);
      logo_x = 0;
      logo_y = flashrom_get_region() == FLASHROM_REGION_EUROPE ? 32 : 0;
      logo_sheet = 1;
      if (img_logo_src.height < 128) logo_red = 0;
      sw_trace("header logo: HDRLOGO.PVR, %s by region, %s (System > Header logo can change it)", logo_y ? "blue (Europe)" : "orange", logo_red ? "with red" : "no red band");
    }
  }
  logo_bare_ok = 0;
  if (logo_sheet && logo_red && (lf = fs_open("/cd/HDRLOGOA.PVR", O_RDONLY)) != FILEHND_INVALID) {
    fs_close(lf);
    t = texman_create();
    draw_load_texture_buffer("HDRLOGOA.PVR", &img_logo_bare, texman_get_tex_data(t));
    logo_bare_ok = img_logo_bare.texture && img_logo_bare.width >= 128 && img_logo_bare.height >= 128;
    if (logo_bare_ok) texman_reserve_memory(img_logo_bare.width, img_logo_bare.height, 2);
    sw_trace("header logo: HDRLOGOA.PVR %s", logo_bare_ok ? "loaded (System > Logo background)" : "not usable");
  }
  if (!have_logo && (lf = fs_open("/cd/THEME/NTSC_U/BG_U_L.PVR", O_RDONLY)) != FILEHND_INVALID) {
    fs_close(lf);
    t = texman_create();
    draw_load_texture_buffer("THEME/NTSC_U/BG_U_L.PVR", &img_logo_src, texman_get_tex_data(t));
    have_logo = img_logo_src.texture && img_logo_src.width >= 128;
    if (have_logo) {
      texman_reserve_memory(img_logo_src.width, img_logo_src.height, 2);
      logo_x = 4;
      logo_y = 34;
      sw_trace("header logo: theme picture (no HDRLOGO.PVR on this card)");
    }
  }
  if (!have_logo) sw_trace("header logo: none, showing the name");

  sw_trace("SWIRL: graphics");
  sw_gfx_init();
  sw_trace("SWIRL: VMU screen");
  sw_vmu_boot_stop();
  sw_mem_check("after power on intro"); /* the power on logo intro: it carries on from the menu, and SWIRL.DAT is next */
  sw_vmu_init();
  sw_trace("SWIRL: VMU.DAT, SHOT.DAT");
  if (!have_vmu_dat) {
    DAT_init(&vmu_dat);
    have_vmu_dat = (DAT_load_parse(&vmu_dat, "VMU.DAT") == 0 && vmu_dat.chunk_size == 192);
  }
  if (!have_shot_dat) {
    DAT_init(&shot_dat);
    have_shot_dat = (DAT_load_parse(&shot_dat, "SHOT.DAT") == 0 && shot_dat.chunk_size == SHOT_CHUNK);
  }
  sw_trace("SWIRL: language");
  sw_lang_load("/cd/LANG.DAT"); /* the translations the Card Manager put on the card, if any */
  sw_bd_init();                 /* the owner's backdrop pictures, if any */
  sw_trace("SWIRL: library and SWIRL.DAT");
  sw_lib_init();
  sw_lib_load_launch_dat();
  sw_lib_set_idle(idle_frame);
  if (settings_boot_reset_take() || settings_take_dirty())
    sw_lib_settings_dirty(); /* Y at start up, or SWIRL's first run with this card: the SWIRL style is saved */
  if (sw_lib_dirty())
    save_countdown = 180; /* also an older SWIRL.DAT taken in: it is written back in today's form */
  lib_sort = sw_lib_prefs()->sort % SW_SORT_COUNT;
  srand((unsigned)rtc_unix_secs());
  sw_trace("SWIRL: music");
  sw_audio_init(); /* no-op when already running */
  gdemu_before_launch = before_launch;
  apply_theme();
  printf("SWIRL: %d games, stats %s\n", sw_lib_count(), sw_lib_stats_loaded() ? "loaded" : "new");
}

FUNCTION(UI_NAME, setup) {
  tab = TAB_HOME;
  mode = MODE_TABS;
  home_sel = 0;
  home_scroll = 0;
  lib_sel = lib_top_row = 0;
  col_sel = col_top = col_game_sel = col_top_row = col_focus_grid = 0;
  sys_sel = 0;
  focus_game = -1;
  tab_anim = 0.f;
  prev_btn = NONE;
  hold_frames = 0;
  rebuild_all();
  sw_vmu_show_logo();
  /* quick resume, only once per power on */
  if (!resume_checked) {
    resume_checked = 1;
    resume_game = sw_lib_prefs()->resume ? sw_lib_last_played() : -1;
    if (resume_game >= 0) {
      mode = MODE_RESUME;
      resume_frames = 300;
      set_focus(resume_game);
    }
  }
}

FUNCTION_INPUT(UI_NAME, handle_input) {
  unsigned int btn = button;
  int pressed = (btn != prev_btn) && btn != NONE;
  if (btn == prev_btn && btn != NONE)
    hold_frames++;
  else
    hold_frames = 0;

  /* Y held while SWIRL started resets the style; ignore it until it is let go so it does not also favourite */
  static int y_from_start = -1;
  if (y_from_start < 0)
    y_from_start = settings_boot_y();
  if (y_from_start) {
    if (btn == Y) {
      prev_btn = btn;
      return;
    }
    y_from_start = 0;
  }

  if (saver_input(btn, pressed)) {
    prev_btn = btn;
    return; /* the screen saver is showing, or the press that closed it */
  }
  if (btn != NONE)
    idle_frames = 0;

  /* remember where the cursor is so a sound can follow what changed */
  const int before[10] = {tab, mode, home_sel, lib_sel, col_sel * 1000 + col_game_sel + col_focus_grid * 100000,
                          sys_sel, detail_disc, opt_sel, vmu_file_sel + vmu_dev_sel * 1000, vmu_confirm};

  switch (mode) {
    case MODE_DETAIL:
      input_detail(btn, pressed);
      break;
    case MODE_OPTIONS:
      input_options(btn, pressed);
      break;
    case MODE_VMU:
      input_vmu(btn, pressed);
      break;
    case MODE_RESUME:
      if (btn == A && pressed) { mode = MODE_TABS; play_game(resume_game, MODE_TABS); }
      else if (btn == B && pressed) { mode = MODE_TABS; show_toast(T(S_WELCOME_BACK)); }
      break;
    case MODE_LAUNCH:
      break;
    case MODE_DIAG:
      input_diag(btn, pressed);
      break;
    case MODE_PADTEST: {
      maple_device_t *dev = maple_enum_type(0, MAPLE_FUNC_CONTROLLER);
      cont_state_t *st = dev ? (cont_state_t *)maple_dev_status(dev) : NULL;
      if (!st || ((st->buttons & CONT_B) && (st->buttons & CONT_START))) mode = MODE_TABS;
    } break;
    default:
      if (surprise_frames) break; /* let the spin finish */
      input_tabs(btn, pressed);
      if (tab == TAB_LIBRARY || tab == TAB_HOME) keyboard_jump();
      break;
  }
  prev_btn = btn;

  if (mode != MODE_LAUNCH && btn != NONE) {
    const int after[10] = {tab, mode, home_sel, lib_sel, col_sel * 1000 + col_game_sel + col_focus_grid * 100000,
                           sys_sel, detail_disc, opt_sel, vmu_file_sel + vmu_dev_sel * 1000, vmu_confirm};
    if (after[0] != before[0])
      sw_audio_sfx(SW_SFX_TAB);
    else if (after[1] != before[1] || after[9] != before[9])
      sw_audio_sfx((after[1] == MODE_TABS || after[9] < before[9]) ? SW_SFX_BACK : SW_SFX_SELECT);
    else
      for (int i = 2; i < 9; i++)
        if (after[i] != before[i]) {
          sw_audio_sfx(SW_SFX_MOVE);
          break;
        }
  }
}

/* While the selection rests, read ahead the sharp covers it is most likely to need next, one per step so
 * a single SD read never lands on a frame where the player is moving. */
static int intro_done;

static void prefetch_tick(void) {
  if (mode != MODE_TABS || saver_on || !intro_done) /* reading ahead would stall the start-up fade */
    return;
  const int *list = NULL;
  int len = 0, sel = 0;
  if (tab == TAB_HOME) {
    list = home_list; len = home_len; sel = home_sel;
  } else if (tab == TAB_LIBRARY) {
    list = lib_list; len = lib_len; sel = lib_sel;
  }
  if (!list || len <= 0 || sel < 0 || sel >= len)
    return;
  switch (focus_frames) {
    case 20: prefetch_large(G(list[sel])); break;
    case 28: if (sel + 1 < len) prefetch_large(G(list[sel + 1])); break;
    case 36: if (sel > 0) prefetch_large(G(list[sel - 1])); break;
    default: break;
  }
}

/* Start up: the screen comes up from black and the dashboard settles into place, instead of appearing
 * all at once when the BIOS hands over. The fade waits until the first covers have loaded (frames come
 * steadily again), so it never stutters, and it is timed by the clock rather than by frames. */
#define INTRO_FADE_MS 450
#define INTRO_MAX_HOLD_MS 1000
static int intro_steady;
static uint64_t intro_start, intro_fade_at, intro_last;

static int intro_holding(void) {
  return !intro_done && !intro_fade_at;
}

static void draw_intro(void) {
  if (intro_done)
    return;
  uint64_t now = timer_ms_gettime64();
  if (!intro_start)
    intro_start = intro_last = now;
  if (!intro_fade_at) {
    intro_steady = (now - intro_last) < 30 ? intro_steady + 1 : 0;
    /* ready: the sharp cover of the first game and the music have loaded, and frames come steadily */
    int loaded = focus_frames > 16 && sw_audio_settled();
    if ((loaded && intro_steady >= 8) || now - intro_start > INTRO_MAX_HOLD_MS) {
      intro_fade_at = now;
      sw_trace("fade in starts (%s)", loaded && intro_steady >= 8 ? "ready" : "waited the longest");
    }
  }
  intro_last = now;
  float t = 0.f;
  if (intro_fade_at) {
    t = (float)(now - intro_fade_at) / INTRO_FADE_MS;
    if (t >= 1.f) {
      intro_done = 1;
      sw_trace("fade in done");
      return;
    }
  }
  float e = t * t * (3.f - 2.f * t); /* smoothstep */
  sw_rect(0, 0, 640, 480, (uint32_t)((1.f - e) * 255.f + 0.5f) << 24);
}

/* ---------- screen saver ----------
 * Starts after the chosen number of minutes without a button press anywhere in SWIRL (not while a game
 * is starting). Any button brings the menu back; that press does nothing else. */

static int saver_on;         /* 1 while shown (or fading out) */
static int saver_leaving;    /* fading back to the menu */
static int saver_style_now;  /* the style being shown */
static int saver_swallow;    /* the button that woke SWIRL is ignored until released */
static uint64_t saver_t0, saver_leave_t0, last_input_ms;

/* per style state */
#define DRIFT_TILES 16
static struct { float x, y, size, speed, drift; int game; } drift[DRIFT_TILES];
static int show_game, show_prev;
static uint64_t show_t0;
static float bounce_x, bounce_y, bounce_dx, bounce_dy;
static int bounce_col;

static uint64_t now_ms(void) { return timer_ms_gettime64(); }

static int saver_eligible(void) {
  return mode == MODE_TABS || mode == MODE_DETAIL || mode == MODE_OPTIONS || mode == MODE_RESUME;
}

static int random_game(void) {
  int n = sw_lib_count();
  return n > 0 ? rand() % n : -1;
}

static void drift_spawn(int i, int anywhere) {
  static const float sizes[3] = {64.f, 92.f, 128.f};
  int layer = rand() % 3;
  drift[i].size = sizes[layer];
  drift[i].speed = 0.18f + layer * 0.16f + (rand() % 100) * 0.001f; /* pixels per frame, nearer is faster */
  drift[i].drift = ((rand() % 200) - 100) * 0.0008f;
  /* spread across the screen: each new tile takes the next of 8 columns, in a scattered order */
  static int col_next;
  static const int order[8] = {0, 5, 2, 7, 3, 6, 1, 4};
  int col = order[col_next++ & 7];
  drift[i].x = col * 80.f + 40.f - drift[i].size / 2 + (float)(rand() % 41 - 20);
  drift[i].y = anywhere ? (float)(rand() % 560) - 40.f : 480.f + (rand() % 120);
  drift[i].game = random_game();
}

static void saver_start(void) {
  if (saver_on && !saver_leaving)
    return;
  sw_prefs *p = sw_lib_prefs();
  saver_style_now = p->saver_style % SAVER_COUNT;
  saver_on = 1;
  saver_leaving = 0;
  saver_t0 = now_ms();
  srand((unsigned)saver_t0);
  for (int i = 0; i < DRIFT_TILES; i++) drift_spawn(i, 1);
  /* nearer (bigger) tiles are drawn last */
  for (int i = 0; i < DRIFT_TILES; i++)
    for (int j = i + 1; j < DRIFT_TILES; j++)
      if (drift[j].size < drift[i].size) { __typeof__(drift[0]) t = drift[i]; drift[i] = drift[j]; drift[j] = t; }
  show_game = random_game();
  show_prev = -1;
  show_t0 = saver_t0;
  bounce_x = 120 + rand() % 300;
  bounce_y = 100 + rand() % 200;
  bounce_dx = (rand() & 1) ? 1.1f : -1.1f;
  bounce_dy = (rand() & 1) ? 0.8f : -0.8f;
  bounce_col = rand() % NUM_ACCENTS;
}

static void saver_stop(void) {
  if (saver_on && !saver_leaving) {
    saver_leaving = 1;
    saver_leave_t0 = now_ms();
  }
}

static int clock_text(char *buf, int len) {
  time_t t = rtc_unix_secs();
  struct tm tmv;
  gmtime_r(&t, &tmv);
  if (tmv.tm_year + 1900 < 2000)
    return 0;
  if (sw_lib_prefs()->clock24)
    snprintf(buf, len, "%02d:%02d", tmv.tm_hour, tmv.tm_min);
  else {
    int h = tmv.tm_hour % 12;
    snprintf(buf, len, "%d:%02d %s", h ? h : 12, tmv.tm_min, tmv.tm_hour < 12 ? "AM" : "PM");
  }
  return 1;
}

static void saver_cover(int game, float x, float y, float size, float alpha, int large) {
  sw_game *g = game >= 0 ? G(game) : NULL;
  if (!g) return;
  image img;
  int ok = large ? get_large(g, &img) : 0;
  if (!ok) ok = get_small(g, &img);
  const float old = sw_get_fade();
  sw_set_fade(old * alpha);
  if (ok) sw_image_rounded(&img, x, y, size, size, size >= 150 ? 8 : 5, C_WHITE);
  else sw_rrect(x, y, size, size, 6, SW_ALPHA(g->color, 0xFF));
  sw_set_fade(old);
}

static void draw_saver_drift(float t) {
  sw_grad_v(0, 0, 640, 480, 0xFF070B16, 0xFF020308);
  for (int i = 0; i < DRIFT_TILES; i++) {
    drift[i].y -= drift[i].speed;
    drift[i].x += drift[i].drift;
    if (drift[i].y < -drift[i].size - 10) {
      float sz = drift[i].size;
      drift_spawn(i, 0);
      drift[i].size = sz; /* keep the layer so the drawing order stays right */
    }
    /* fade in at the bottom, out at the top, and farther tiles dimmer */
    float edge = drift[i].y < 60 ? (drift[i].y + drift[i].size) / (60 + drift[i].size) : (drift[i].y > 380 ? (480 - drift[i].y) / 100.f : 1.f);
    if (edge < 0) edge = 0;
    if (edge > 1) edge = 1;
    float depth = 0.35f + 0.65f * (drift[i].size - 64.f) / 64.f;
    saver_cover(drift[i].game, drift[i].x, drift[i].y, drift[i].size, edge * depth, 0);
  }
  (void)t;
}

static void draw_saver_showcase(float t) {
  const uint64_t now = now_ms();
  const float period = 9000.f;
  float k = (now - show_t0) / period;
  if (k >= 1.f) {
    show_prev = show_game;
    show_game = random_game();
    show_t0 = now;
    k = 0.f;
  }
  sw_game *g = show_game >= 0 ? G(show_game) : NULL;
  uint32_t base = g ? g->color : C_DEEP;
  sw_rect(0, 0, 640, 480, 0xFF030409);
  sw_glow(320, 190, 250, SW_ALPHA(base, 0x55));
  /* each game fades in, drifts and grows a little, then fades out */
  float a = k < 0.12f ? k / 0.12f : (k > 0.88f ? (1.f - k) / 0.12f : 1.f);
  float size = 208.f + 18.f * k;
  float x = 320 - size / 2 + (k - 0.5f) * 24.f, y = 60 + (1.f - k) * 6.f;
  if (g) {
    const float old = sw_get_fade();
    sw_set_fade(old * a);
    sw_shadow(x, y + 6, size, size, 22, 0xA0000000);
    sw_set_fade(old);
    saver_cover(show_game, x, y, size, a, 1);
    sw_set_fade(old * a);
    sw_text_center(SWF_HEAD, 320, 300, 20, C_WHITE, g->item->name);
    sw_set_fade(old);
  }
  char buf[16];
  if (clock_text(buf, sizeof(buf)))
    sw_text_center(SWF_UI, 320, 420, 14, C_DIM, buf);
  (void)t;
}

static void draw_saver_swirl(float t) {
  sw_rect(0, 0, 640, 480, 0xFF020308);
  /* the whole figure wanders slowly around the screen */
  float cx = 320 + 150 * sinf(t * 0.07f), cy = 230 + 90 * sinf(t * 0.053f + 1.3f);
  const int arms = 3, dots = 24;
  for (int a = 0; a < arms; a++) {
    for (int i = 0; i < dots; i++) {
      float f = (float)i / dots;
      float ang = t * 0.6f + a * (6.2832f / arms) + f * 5.5f;
      float r = 14 + f * 150 + 6 * sinf(t * 1.3f + i * 0.4f);
      float x = cx + cosf(ang) * r, y = cy + sinf(ang) * r * 0.82f;
      uint32_t col = mix(C_ORANGE, C_WHITE, 0.5f + 0.5f * sinf(t * 0.8f + f * 4.f + a));
      uint8_t al = (uint8_t)(40 + 190 * (1.f - f));
      if (i % 3 == 0)
        sw_glow(x, y, 8 + 14 * (1.f - f), SW_ALPHA(col, al / 2));
      sw_circle(x, y, 1.8f + 2.8f * (1.f - f), SW_ALPHA(col, al));
    }
  }
  float pulse = 0.75f + 0.25f * sinf(t * 1.1f);
  sw_glow(cx, cy, 70, SW_ALPHA(C_ORANGE, (uint8_t)(0x50 * pulse)));
  sw_text_center(SWF_TITLE, cx, cy - 18, 30, SW_ALPHA(C_WHITE, (uint8_t)(255 * pulse)), T(S_STYLE_SWIRL));
  char buf[16];
  if (clock_text(buf, sizeof(buf)))
    sw_text_center(SWF_UI, cx, cy + 22, 14, C_DIM, buf);
}

static void draw_saver_bounce(float t) {
  sw_rect(0, 0, 640, 480, 0xFF010204);
  char buf[16];
  int has_clock = clock_text(buf, sizeof(buf));
  const float w = 190, h = has_clock ? 92 : 64;
  bounce_x += bounce_dx;
  bounce_y += bounce_dy;
  int hit = 0;
  if (bounce_x < 12) { bounce_x = 12; bounce_dx = -bounce_dx; hit = 1; }
  if (bounce_x + w > 628) { bounce_x = 628 - w; bounce_dx = -bounce_dx; hit = 1; }
  if (bounce_y < 12) { bounce_y = 12; bounce_dy = -bounce_dy; hit = 1; }
  if (bounce_y + h > 468) { bounce_y = 468 - h; bounce_dy = -bounce_dy; hit = 1; }
  if (hit) bounce_col = (bounce_col + 1) % NUM_ACCENTS;
  uint32_t col = accents[bounce_col].col;
  sw_glow(bounce_x + w / 2, bounce_y + h / 2, 150, SW_ALPHA(col, 0x38));
  sw_rrect(bounce_x, bounce_y, w, h, 16, SW_ALPHA(col, 0x30));
  sw_rrect_outline(bounce_x, bounce_y, w, h, 16, 2, col);
  sw_text_center(SWF_TITLE, bounce_x + w / 2, bounce_y + 14, 30, C_WHITE, T(S_STYLE_SWIRL));
  if (has_clock)
    sw_text_center(SWF_UI, bounce_x + w / 2, bounce_y + 58, 14, SW_ALPHA(col, 0xFF), buf);
  (void)t;
}

static void draw_saver_dim(float t) {
  /* the menu stays visible underneath, dimmed, breathing very slowly */
  float a = 0.80f + 0.05f * sinf(t * 0.5f);
  sw_rect(0, 0, 640, 480, (uint32_t)(a * 255.f) << 24);
}

static void draw_saver(void) {
  if (!saver_on)
    return;
  const uint64_t now = now_ms();
  float t = (now - saver_t0) / 1000.f;
  /* fade in over 1.5 s (the dim style over 3 s), out over 0.3 s */
  float in = t / (saver_style_now == SAVER_DIM ? 3.f : 1.5f);
  float vis = in > 1.f ? 1.f : in;
  if (saver_leaving) {
    float out = 1.f - (now - saver_leave_t0) / 300.f;
    if (out <= 0.f) {
      saver_on = saver_leaving = 0;
      last_input_ms = now;
      return;
    }
    if (out < vis) vis = out;
  }
  vis = vis * vis * (3.f - 2.f * vis);
  const float old = sw_get_fade();
  sw_set_fade(vis);
  switch (saver_style_now) {
    case SAVER_DRIFT: draw_saver_drift(t); break;
    case SAVER_SHOWCASE: draw_saver_showcase(t); break;
    case SAVER_SWIRL: draw_saver_swirl(t); break;
    case SAVER_BOUNCE: draw_saver_bounce(t); break;
    default: draw_saver_dim(t); break;
  }
  sw_set_fade(old);
}

/* called for every input poll: returns 1 when the input should go no further */
static int saver_input(unsigned int btn, int pressed) {
  const uint64_t now = now_ms();
  if (!last_input_ms)
    last_input_ms = now;
  if (saver_swallow) {
    if (btn == NONE) saver_swallow = 0;
    return 1;
  }
  if (btn != NONE) {
    last_input_ms = now;
    if (saver_on) {
      if (pressed) saver_stop();
      saver_swallow = 1;
      return 1;
    }
    return 0;
  }
  sw_prefs *p = sw_lib_prefs();
  if (!saver_on && p->attract && saver_eligible() && now - last_input_ms > (uint64_t)p->saver_min * 60000u)
    saver_start();
  return saver_on;
}

FUNCTION(UI_NAME, drawOP) {
  sw_gfx_frame();
  sw_rect(0, 0, 640, 480, mix(C_DEEP, ambient_color(), 0.35f));
}

FUNCTION(UI_NAME, drawTR) {
  /* per frame timers */
  if (amb_t < 1.f) amb_t = amb_t + 0.08f > 1.f ? 1.f : amb_t + 0.08f;
  if (intro_holding()) tab_anim = 0.f; /* the dashboard slides in with the fade */
  else if (tab_anim < 1.f) {
    const float step = intro_done ? 0.1f : 0.035f;
    tab_anim = tab_anim + step > 1.f ? 1.f : tab_anim + step;
  }
  focus_frames++;
  frame_no++;
  prefetch_tick();
  if (toast_frames > 0) toast_frames--;
  if (!waiting_for_save) {
  /* VMU writes run on a worker thread so the music keeps streaming while they happen */
  if (save_countdown > 0 && --save_countdown == 0 && sw_lib_dirty()) {
    extern int sw_autosave_like_manual;
    if (sw_autosave_like_manual) {
      /* the same save as System > Save to VMU: SWIRL.DAT and openMenu's settings file */
      sw_lib_mark_dirty();
      sw_lib_settings_dirty();
    }
    int r = sw_lib_save_async();
    if (r == -7 || r == -1) { /* card not answering, or a save still running: try again shortly */
      save_countdown = 120 * (save_tries < 5 ? ++save_tries : 5);
      save_last = r;
      sw_lib_retrying(1);
    }
  }
  {
    int r;
    if (sw_lib_save_result(&r)) {
      sw_mem_check("after save");
      save_outcome = r;
      save_hold = 120; /* T(S_SAVING) stays up 2 s longer, so it is never switched off too soon */
    }
    if (save_hold > 0 && --save_hold == 0 && save_outcome != 1) {
      const int r2 = save_outcome;
      save_outcome = 1;
      save_msg_frames = 150;
      sw_trace("save: result %d shown", r2);
      sw_lib_retrying(0);
      if (r2 == 0) {
        snprintf(save_msg, sizeof(save_msg), "%s", T(S_SAVED_TO_VMU));
        save_msg_kind = SW_VMU_SAVED;
        save_tries = 0;
      } else if (r2 == -2) {
        /* no memory card, or no room: trying again won't help; the next change tries again */
        snprintf(save_msg, sizeof(save_msg), "%s", T(S_NO_VMU_SPACE_LONG));
        save_msg_kind = SW_VMU_NO_SPACE;
        save_tries = 0;
      } else if (r2 == -8) {
        /* the card that holds SWIRL.DAT is full: only freeing space helps */
        const int n = sw_lib_blocks_short();
        snprintf(save_msg, sizeof(save_msg), n == 1 ? T(S_NO_SPACE_FREE_ONE) : T(S_NO_SPACE_FREE_N), n);
        save_msg_kind = SW_VMU_NO_SPACE;
        save_tries = 0;
      } else if (save_tries < 5) {
        /* a busy or slow card: try again after 2, 4, 6, 8 and 10 seconds */
        save_countdown = 120 * ++save_tries;
        save_last = r2;
        sw_lib_retrying(1);
        save_msg_frames = 0; /* the banner counts down to the next try */
      } else {
        snprintf(save_msg, sizeof(save_msg), "%s", T(S_NOT_SAVED_CHECK));
        save_msg_kind = SW_VMU_CHECK;
        save_tries = 0;
      }
    }
    if (save_msg_frames > 0 && !save_hold) save_msg_frames--;
  }

  vmu_status();
  if (frame_no % 120 == 0)
    sw_mem_check(NULL); /* every 2 s: damage stops here, close to when it happened */
  sw_vmu_tick();
  sw_audio_poll();
  tick_surprise();
  tick_resume();
  vmu_tick();
  if (mode == MODE_LAUNCH) tick_launch();
  }

  draw_ambient(C_DEEP);

  const float e = 1.f - (1.f - tab_anim) * (1.f - tab_anim) * (1.f - tab_anim);
  const float slide = (1.f - e) * 24.f;


  draw_header();
  sw_set_fade(e);
  if (mode == MODE_DETAIL || mode == MODE_OPTIONS || (mode == MODE_LAUNCH && launch_from_detail)) {
    draw_detail(slide);
  } else if (mode == MODE_VMU) {
    draw_vmu_manager();
  } else {
    switch (tab) {
      case TAB_HOME: draw_home(slide); break;
      case TAB_LIBRARY: draw_library(slide); break;
      case TAB_COLLECTIONS: draw_collections(slide); break;
      case TAB_SYSTEM: draw_system(slide); break;
    }
  }
  sw_set_fade(1.f);

  if (mode == MODE_PADTEST) draw_padtest();
  if (mode == MODE_DIAG) draw_diag();
  if (mode == MODE_OPTIONS) draw_options();
  if (mode == MODE_RESUME) draw_resume();
  if (mode == MODE_LAUNCH) draw_launch();

  char bbuf[96];
  const char *banner = saver_on ? NULL : save_banner(bbuf, sizeof(bbuf));
  if (!banner && !saver_on && mode == MODE_TABS && tab == TAB_SYSTEM && sys_rows[sys_sel] == SYS_STYLE &&
      style_values[sys_style] != (int)settings_get()->ui) {
    /* the style is the one setting that isn't saved by itself: it takes effect (and saves) when A is pressed */
    snprintf(bbuf, sizeof(bbuf), T(S_HINT_SWITCH_STYLE), T(style_names[sys_style]));
    banner = bbuf;
  }
  if (banner) {
    const float w = sw_text_width(SWF_SMALL, 12, banner) + 28;
    sw_rrect(320 - w / 2, 404, w, 28, 14, 0xF0161E33);
    sw_text_center(SWF_SMALL, 320, 411, 12, C_WHITE, banner);
  }
  if (toast_frames > 0) {
    float a = toast_frames > 20 ? 1.f : toast_frames / 20.f;
    sw_set_fade(a);
    const float ty = banner ? 368.f : 404.f; /* above the save banner when both show */
    float w = sw_text_width(SWF_SMALL, 12, toast) + 28;
    if (w > 600) w = 600; /* a long translation is clipped with dots rather than running off the panel */
    sw_rrect(320 - w / 2, ty, w, 28, 14, 0xF0161E33);
    sw_text_clip(SWF_SMALL, 320 - w / 2 + 14, ty + 7, 12, C_WHITE, toast, w - 28);
    sw_set_fade(1.f);
  }
#ifdef SW_SAVER_DEMO
  /* test build: shows every screen saver in turn, 7 s each */
  if (intro_done) {
    static uint64_t demo_t;
    static int demo_i = -1;
    if (!demo_t || now_ms() - demo_t > 7000) {
      demo_t = now_ms();
      demo_i = (demo_i + 1) % SAVER_COUNT;
      sw_lib_prefs()->saver_style = (uint8_t)demo_i;
      saver_on = 0;
      saver_start();
    }
  }
#endif
  draw_saver();
  draw_intro();
}
