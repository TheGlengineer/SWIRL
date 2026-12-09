/*
 * SWIRL: game library model, collections and play stats (saved to VMU).
 */
#pragma once

#include <stdint.h>

struct gd_item;
struct db_item;

typedef struct sw_game {
  const struct gd_item *item; /* disc 1 of the set */
  struct db_item *meta;       /* NULL when META.DAT has no entry */
  uint32_t key;               /* stable id for stats */
  uint8_t discs;              /* number of discs in the set */
  uint8_t year_ok;
  uint16_t year;
  uint32_t color;             /* placeholder art colour */
} sw_game;

typedef struct sw_stat {
  uint32_t key;
  uint16_t plays;
  uint8_t fav;
  uint8_t flags;
  uint32_t last; /* unix seconds from the Dreamcast clock */
} sw_stat;

enum sw_sort { SW_SORT_NAME = 0, SW_SORT_RECENT, SW_SORT_PLAYS, SW_SORT_YEAR, SW_SORT_CARD, SW_SORT_COUNT };
/* A GDMENU card divider: a slot whose name is a run of the same mark on both sides, "*****USA*****" or
   "--- Arcade ---". Dividers are not games: they are hidden from every list and become sections (collections
   named after the label, holding the games that follow them on the card) and headings of the Card order sort.
   Returns the label's length and copies it into label (empty for a bare line of marks), or -1 if not one. */
int sw_lib_divider_label(const char *name, char *label, int cap);

typedef struct sw_collection {
  char name[32];
  int count;
  int id;
} sw_collection;

int sw_lib_init(void);
int sw_lib_count(void);
sw_game *sw_lib_game(int idx);

/* the description in the menu's language (2.17), the English one, or NULL when META.DAT has none */
const char *sw_lib_desc(const sw_game *g);

/* stats */
sw_stat *sw_stat_get(const sw_game *g, int create);
int sw_lib_is_fav(const sw_game *g);
void sw_lib_toggle_fav(const sw_game *g);
void sw_lib_mark_played(const sw_game *g);
int sw_lib_save(void);               /* save now and wait until it is done; 0 on success */
void sw_lib_finish(void);            /* let a save in progress finish (before anything else uses the VMU) */
void sw_lib_set_idle(void (*fn)(void)); /* draws a frame while waiting for a save */
int sw_lib_save_async(void);         /* save on a worker thread; 0 started, -1 busy, -7 card not answering */
int sw_lib_save_result(int *rv);     /* 1 once when a save finished, with its result */
int sw_lib_busy(void);               /* a save is running */
void sw_lib_settings_dirty(void);    /* openMenu's settings (style, beep) changed and need saving too */
const char *sw_lib_save_status(char *buf, int len); /* one line for System > Save */
int sw_lib_blocks_short(void);       /* after a save failed for space (-8): blocks missing on the card */
void sw_lib_retrying(int on);        /* the menu will (1) or will not (0) try a failed save again by itself */
int sw_lib_dirty(void);
void sw_lib_mark_dirty(void);
int sw_lib_stats_loaded(void);

/* settings kept in SWIRL.DAT */
typedef struct sw_prefs {
  uint8_t clock24;
  uint8_t rumble;
  uint8_t sort;
  uint8_t attract;
  /* added in SWIRL.DAT version 2 */
  uint8_t accent;    /* index into the accent colour table */
  uint8_t backdrop;  /* 0 cover colour, 1 night, 2 seasonal */
  uint8_t music;     /* menu music on */
  uint8_t sfx;       /* navigation sounds on */
  uint8_t resume;    /* start on the last played game */
  uint8_t music_vol; /* 0..10 */
  uint8_t sfx_vol;   /* 0..10 */
  uint8_t quality;   /* 0 high (32 bit + anti-aliasing), 1 standard (16 bit, as openMenu) */
  /* screen saver: "attract" above turns it on or off */
  uint8_t saver_style; /* index into the screen saver list */
  uint8_t saver_min;   /* minutes without input before it starts, 1..30 */
  uint8_t gameid_off; /* 1: no Game ID for a VM2 / VMU Pro at launch (0, on, in older saves) */
  uint8_t swirl_style_set; /* 1 once SWIRL has switched OPENMENU.CFG's style to SWIRL (done once per card) */
  /* added in SWIRL.DAT version 4 (2.15): the prefs block grew from 16 to 20 bytes, see sw_save.h */
  uint8_t logo;        /* header logo: 0 by the console's region, 1 orange, 2 blue (Europe), 3 red (2.18) */
  uint8_t start;       /* how games start unless set per game: 0 animation and SEGA screen, 1 animation only,
                          2 SEGA screen only, 3 straight to the game (SW_START_*) */
  uint8_t video;       /* video unless set per game: 0 force VGA, 1 the game's default */
  uint8_t lang;        /* menu language: 0 the console's setting, else SW_LANG_* (sw_lang.h); 2.16 on, the
                          reserved byte of 2.15 (zero there, so a 2.15 save reads as Auto) */
  /* added in SWIRL.DAT version 5 (2.17): a PRF5 block after PRF4, see sw_save.h */
  uint8_t motion_off;  /* 1: backdrops hold still (System > Backdrop motion Off) */
  uint8_t picture;     /* 0: a built in backdrop; 1..SW_BG_MAX: that picture from BG.DAT is the backdrop */
  uint8_t pic_dim;     /* 0..10 darkening over the picture (4 when the save has no PRF5 block) */
  uint8_t opts5;       /* the fourth byte of the PRF5 block (zero before 2.17.1; a 2.17.0 menu clears it on read):
                          bit 2 the menu at 50 Hz on a European TV (2.17.1); bits 0-1 what Home shows (2.18,
                          SW_HOME_*; a 2.17.1 menu keeps them, older ones read Recent then all games); bit 3
                          Up and Down on Home skip five games; bits 4-6 the order of Home's games (SW_SORT_*);
                          bit 7 the header logo without its white plate (all 2.18; a 2.17.1 menu drops bits 3-7) */
} sw_prefs;
#define SW_OPT5_PAL50 0x04
#define SW_OPT5_HOME 0x03
#define SW_OPT5_HOME_SKIP 0x08
#define SW_OPT5_HOME_SORT 0x70
#define SW_OPT5_LOGO_BARE 0x80
#define SW_OPT5_KNOWN 0xFF /* bits kept when the file is read (every bit has a meaning from 2.18 on) */
static inline int sw_prefs_pal50(const sw_prefs *p) { return (p->opts5 & SW_OPT5_PAL50) != 0; }
/* System > Home shows (2.18): the recently played games then every game (as always), only the recently played,
   or the favorites. A value no SWIRL knows reads as the first. */
enum { SW_HOME_RECENT_ALL = 0, SW_HOME_RECENT, SW_HOME_FAVORITES, SW_HOME_COUNT };
static inline int sw_prefs_home(const sw_prefs *p) {
  const int h = p->opts5 & SW_OPT5_HOME;
  return h < SW_HOME_COUNT ? h : SW_HOME_RECENT_ALL;
}
static inline void sw_prefs_set_home(sw_prefs *p, int h) { p->opts5 = (uint8_t)((p->opts5 & ~SW_OPT5_HOME) | (h & SW_OPT5_HOME)); }
/* the order of Home's games (2.18): a Library sort; a value no SWIRL knows reads as by name */
static inline int sw_prefs_home_sort(const sw_prefs *p) {
  const int s = (p->opts5 & SW_OPT5_HOME_SORT) >> 4;
  return s < 5 /* SW_SORT_COUNT */ ? s : 0;
}
static inline void sw_prefs_set_home_sort(sw_prefs *p, int s) { p->opts5 = (uint8_t)((p->opts5 & ~SW_OPT5_HOME_SORT) | ((s << 4) & SW_OPT5_HOME_SORT)); }
#define SW_BG_MAX 8
#define SW_BACKDROP_COUNT 8 /* cover colour, night, seasonal, tide, spiral, starfield, embers, horizon */
enum { SW_START_BOTH = 0, SW_START_ANIMATION, SW_START_LICENSE, SW_START_NONE, SW_START_COUNT };
enum { SW_LOGO_REGION = 0, SW_LOGO_ORANGE, SW_LOGO_BLUE, SW_LOGO_RED /* 2.18, needs a 2.18 logo sheet */, SW_LOGO_COUNT };
sw_prefs *sw_lib_prefs(void);
void sw_lib_note_style_set(void); /* SWIRL took the style over: remember it (saved, without touching the other settings) */
int sw_lib_early_quality(void); /* before the screen is set up: 1 for high */
int sw_lib_menu_card(void);     /* a VM2 / VMU Pro is switched to the menu's own card; 1 when a file came with it */
int sw_lib_late_card(void);     /* a card that attached after start up: 1 when its SWIRL.DAT was taken in */

/* per game launch settings, kept in sw_stat.flags */
enum { SW_REGION_AUTO = 0, SW_REGION_JAPAN, SW_REGION_USA, SW_REGION_EUROPE };
enum { SW_BOOT_NONE = 0, SW_BOOT_ANIMATION, SW_BOOT_LICENSE, SW_BOOT_BOTH };
/* The default start: boot animation and SEGA screen, the way the console, GDMENU and openMenu start a game.
   Skipping them is a per game choice, since a game may rely on what the BIOS sets up during the SEGA screen. */
#define SW_BOOT_DEFAULT SW_BOOT_BOTH
typedef struct sw_launch {
  int region; /* SW_REGION_* */
  int vga;    /* 1 force VGA (default), 0 leave it to the game */
  int boot;   /* SW_BOOT_* */
} sw_launch;
sw_launch sw_lib_launch_get(const sw_game *g);
void sw_lib_launch_set(const sw_game *g, sw_launch l);
/* the settings a game starts with when nothing is set for it: System > Start games with and Video (2.15),
   otherwise SW_BOOT_DEFAULT and Force VGA */
sw_launch sw_lib_launch_default(void);
/* what a game starts with before any choice made on the console: the default above, with the Start with and
   Video set for this game in Card Manager's Edit window (LAUNCH.DAT, 2.18) on top */
sw_launch sw_lib_launch_base(const sw_game *g);
int sw_lib_launch_from_pc(const sw_game *g); /* 1 when LAUNCH.DAT holds a choice for this game */
void sw_lib_load_launch_dat(void);           /* reads /cd/LAUNCH.DAT; a missing or damaged file means no choices */
/* LAUNCH.DAT, plain so tests/host can check it: "SWLN", version 1, count, then one byte per slot (index = slot
   number): bit 2 Game default video with SW_LAUNCH_VIDEO_SET, bits 3-4 the boot mode with SW_LAUNCH_BOOT_SET.
   Returns the number of slots taken in, 0 for a file that is not one. */
#define SW_LAUNCH_BOOT_SET 0x20
#define SW_LAUNCH_VIDEO_SET 0x40
int sw_launch_dat_parse(const uint8_t *data, int len, uint8_t *out, int cap, uint8_t *vmax);
/* The top of a game's VMU block range from LAUNCH.DAT, 0 for none. Never from the META record: its spare
   byte holds stray values in the community database (2.18.0-beta.1 read it and showed ranges nobody set). */
int sw_lib_vmu_max(const sw_game *g);

/* the most recently played game, or -1 */
int sw_lib_last_played(void);

/* views: fill out[] with game indices, return count */
int sw_lib_view_all(int *out, int sort);
int sw_lib_view_recent(int *out, int max);
int sw_lib_view_favorites(int *out, int sort); /* the favorites, for Home (2.18) */
int sw_lib_early_pal50(void); /* after sw_lib_early_quality: the TV refresh setting from SWIRL.DAT (2.17.1) */
int sw_lib_collections(sw_collection *out, int max);
int sw_lib_view_collection(int id, int *out, int sort);

/* helpers */
const char *sw_lib_genre_name(const sw_game *g);
int sw_lib_players(const sw_game *g);
void sw_lib_disc_list(const sw_game *g, const struct gd_item **out, int *count, int max);
void sw_lib_format_last_played(uint32_t last, char *out, int len);
uint32_t sw_now(void);
