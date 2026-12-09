/* SWIRL host check for the SWIRL.DAT reader (ui/swirl/sw_save.c): every file in tests/host/savefiles, written by
   a released SWIRL, must read back with its two favourites, and a file written now must read back the same.
   Built by run.sh with the sanitizers. Usage: save_check <file> ... */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ui/swirl/sw_save.h"

/* keys of the two favourites in the test library: fnv1a(product, name) as sw_lib.c computes it */
static uint32_t fnv1a(const char *a, const char *b) {
  uint32_t h = 2166136261u;
  for (; a && *a; a++) h = (h ^ (uint8_t)*a) * 16777619u;
  h = (h ^ '|') * 16777619u;
  for (; b && *b; b++) h = (h ^ (uint8_t)*b) * 16777619u;
  return h ? h : 1;
}

static int check(const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f) {
    printf("%s: cannot open\n", path);
    return 1;
  }
  uint8_t buf[4096];
  int len = (int)fread(buf, 1, sizeof(buf), f);
  fclose(f);
  sw_prefs p;
  sw_stat st[SW_SAVE_MAX_STATS];
  int n = 0, layout = 0;
  uint32_t seq = 0;
  if (sw_save_parse(buf, len, &p, st, &n, &layout, &seq) != 0) {
    printf("%s: not read\n", path);
    return 1;
  }
  const uint32_t want[2] = {fnv1a("SWT0024", "BEATS OF RAGE"), fnv1a("SWT0002", "CRAZY TAXI")};
  int favs = 0, found = 0;
  for (int i = 0; i < n; i++) {
    favs += st[i].fav != 0;
    for (int w = 0; w < 2; w++)
      if (st[i].key == want[w] && st[i].fav) found++;
  }
  printf("%s: layout %d, %d stats, %d favourites, seq %lu, music %d sfx %d quality %d saver %d min logo %d start %d video %d\n",
         path, layout, n, favs, (unsigned long)seq, p.music, p.sfx, p.quality, p.saver_min, p.logo, p.start, p.video);
  if (layout < SW_SAVE_LAYOUT_V4 && (p.logo != 0 || p.start != 0 || p.video != 0 || p.lang)) {
    printf("  an older layout must read with the version 4 bytes at zero\n");
    return 1;
  }
  if (layout < SW_SAVE_LAYOUT_CURRENT && (p.motion_off != 0 || p.picture != 0 || p.pic_dim != 4 || p.opts5 != 0)) {
    printf("  an older layout must read with the version 5 bytes at their defaults (dim 4)\n");
    return 1;
  }
  if (found != 2 || favs != 2) {
    printf("  expected the two favourites of the test library\n");
    return 1;
  }
  /* what the current writer makes of it reads back the same */
  uint8_t out[4096];
  const int olen = sw_save_build(out, &p, st, n, seq + 1);
  sw_prefs p2;
  sw_stat st2[SW_SAVE_MAX_STATS];
  int n2 = 0, layout2 = 0;
  uint32_t seq2 = 0;
  if (sw_save_parse(out, olen, &p2, st2, &n2, &layout2, &seq2) != 0 || n2 != n || layout2 != SW_SAVE_LAYOUT_CURRENT ||
      seq2 != seq + 1 || memcmp(&p2, &p, sizeof(p)) != 0 || memcmp(st2, st, n * sizeof(sw_stat)) != 0) {
    printf("  written again, it does not read back the same\n");
    return 1;
  }
  /* TV refresh (2.17.1): the 50 Hz bit survives a write and a read. In 2.17.1 the bits no SWIRL knew were
     dropped; from 2.18 every bit of the byte has a meaning, so the one beside it is kept too */
  {
    sw_prefs q = p;
    q.opts5 = SW_OPT5_PAL50 | 0x80;
    uint8_t o2[4096];
    const int l2 = sw_save_build(o2, &q, st, n, seq + 2);
    sw_prefs q2;
    sw_stat sq[SW_SAVE_MAX_STATS];
    int nq = 0, lq = 0;
    uint32_t sqn = 0;
    if (sw_save_parse(o2, l2, &q2, sq, &nq, &lq, &sqn) != 0 || q2.opts5 != (SW_OPT5_PAL50 | 0x80) || !sw_prefs_pal50(&q2)) {
      printf("  the TV refresh setting does not survive a write and a read (%02x)\n", q2.opts5);
      return 1;
    }
  }
  /* Home shows (2.18): bits 0 and 1 of the same byte survive next to the TV refresh bit; the value no SWIRL
     knows (3) reads as the first choice */
  {
    sw_prefs q = p;
    q.opts5 = 0;
    sw_prefs_set_home(&q, SW_HOME_FAVORITES);
    q.opts5 |= SW_OPT5_PAL50;
    uint8_t o3[4096];
    const int l3 = sw_save_build(o3, &q, st, n, seq + 3);
    sw_prefs q3;
    sw_stat s3[SW_SAVE_MAX_STATS];
    int n3b = 0, l3b = 0;
    uint32_t sq3 = 0;
    if (sw_save_parse(o3, l3, &q3, s3, &n3b, &l3b, &sq3) != 0 || sw_prefs_home(&q3) != SW_HOME_FAVORITES || !sw_prefs_pal50(&q3)) {
      printf("  the Home shows setting does not survive a write and a read (%02x)\n", q3.opts5);
      return 1;
    }
    sw_prefs_set_home(&q3, SW_HOME_RECENT);
    if (sw_prefs_home(&q3) != SW_HOME_RECENT || !sw_prefs_pal50(&q3)) {
      printf("  setting Home shows disturbs the TV refresh bit (%02x)\n", q3.opts5);
      return 1;
    }
    q3.opts5 = 0x03;
    if (sw_prefs_home(&q3) != SW_HOME_RECENT_ALL) {
      printf("  an unknown Home shows value must read as Recent, then all games\n");
      return 1;
    }
    /* 2.18's other bits of the same byte: Home order, Home up and down, the logo without its plate. Each
       keeps to its own bits, all of them survive a write and a read, and an order no SWIRL knows reads as
       by name */
    q3.opts5 = 0;
    sw_prefs_set_home(&q3, SW_HOME_RECENT);
    sw_prefs_set_home_sort(&q3, 4);
    q3.opts5 |= SW_OPT5_PAL50 | SW_OPT5_HOME_SKIP | SW_OPT5_LOGO_BARE;
    if (q3.opts5 != (0x01 | 0x04 | 0x08 | 0x40 | 0x80) || sw_prefs_home(&q3) != SW_HOME_RECENT || sw_prefs_home_sort(&q3) != 4) {
      printf("  the 2.18 settings do not sit in their own bits (%02x)\n", q3.opts5);
      return 1;
    }
    {
      const int l5 = sw_save_build(o3, &q3, st, n, seq + 5);
      sw_prefs q5;
      if (sw_save_parse(o3, l5, &q5, s3, &n3b, &l3b, &sq3) != 0 || q5.opts5 != q3.opts5) {
        printf("  the 2.18 settings do not survive a write and a read (%02x)\n", q5.opts5);
        return 1;
      }
    }
    sw_prefs_set_home_sort(&q3, 2);
    if (sw_prefs_home_sort(&q3) != 2 || sw_prefs_home(&q3) != SW_HOME_RECENT || !(q3.opts5 & SW_OPT5_HOME_SKIP) || !(q3.opts5 & SW_OPT5_LOGO_BARE) || !sw_prefs_pal50(&q3)) {
      printf("  setting the Home order disturbs its neighbours (%02x)\n", q3.opts5);
      return 1;
    }
    q3.opts5 = 0x70;
    if (sw_prefs_home_sort(&q3) != 0) {
      printf("  an unknown Home order must read as by name\n");
      return 1;
    }
    /* LAUNCH.DAT (2.18): the file Card Manager writes, a short one, a wrong version, and not one at all */
    {
      const uint8_t good[] = {'S', 'W', 'L', 'N', 1, 0, 5, 0, 0, 0, 0, 0x64, 0x40};
      uint8_t slots[16];
      memset(slots, 0xEE, sizeof(slots));
      if (sw_launch_dat_parse(good, (int)sizeof(good), slots, 16, NULL) != 5 || slots[3] != 0x64 || slots[4] != 0x40 || slots[0] != 0 || slots[5] != 0xEE) {
        printf("  LAUNCH.DAT is not read as written\n");
        return 1;
      }
      if (sw_launch_dat_parse(good, (int)sizeof(good) - 2, slots, 16, NULL) != 3) {
        printf("  a short LAUNCH.DAT must give the slots that are there\n");
        return 1;
      }
      if (sw_launch_dat_parse(good, (int)sizeof(good), slots, 2, NULL) != 2) {
        printf("  LAUNCH.DAT must not be read past the room given\n");
        return 1;
      }
      uint8_t bad[sizeof(good)];
      memcpy(bad, good, sizeof(good));
      bad[4] = 3;
      if (sw_launch_dat_parse(bad, (int)sizeof(bad), slots, 16, NULL) != 0 || sw_launch_dat_parse((const uint8_t *)"OPENMENU", 8, slots, 16, NULL) != 0 || sw_launch_dat_parse(good, 5, slots, 16, NULL) != 0) {
        printf("  a LAUNCH.DAT of another version, or a file that is not one, must give nothing\n");
        return 1;
      }
      /* version 2 (2.18.0-beta.2): the tops of the VMU block ranges follow the start bytes */
      const uint8_t two[] = {'S', 'W', 'L', 'N', 2, 0, 4, 0, 0, 0, 0x40, 0, 0, 0, 0, 38};
      uint8_t vmax[16];
      memset(vmax, 0xEE, sizeof(vmax));
      if (sw_launch_dat_parse(two, (int)sizeof(two), slots, 16, vmax) != 4 || slots[2] != 0x40 || vmax[3] != 38 || vmax[2] != 0 || vmax[4] != 0 || vmax[15] != 0) {
        printf("  a version 2 LAUNCH.DAT must give the start bytes and the block ranges\n");
        return 1;
      }
      if (sw_launch_dat_parse(two, (int)sizeof(two) - 1, slots, 16, vmax) != 4 || vmax[3] != 0 || vmax[2] != 0) {
        printf("  a version 2 LAUNCH.DAT cut short must give the ranges that are there and no more\n");
        return 1;
      }
      memset(vmax, 0xEE, sizeof(vmax));
      if (sw_launch_dat_parse(good, (int)sizeof(good), slots, 16, vmax) != 5 || vmax[0] != 0 || vmax[4] != 0) {
        printf("  a version 1 LAUNCH.DAT has no block ranges\n");
        return 1;
      }
    }
    q3.logo = SW_LOGO_RED;
    const int l4 = sw_save_build(o3, &q3, st, n, seq + 4);
    if (sw_save_parse(o3, l4, &q, s3, &n3b, &l3b, &sq3) != 0 || q.logo != SW_LOGO_RED) {
      printf("  the red header logo does not survive a write and a read\n");
      return 1;
    }
  }
  if (olen != sw_save_size(n)) {
    printf("  sw_save_size disagrees with sw_save_build\n");
    return 1;
  }
  /* what an older SWIRL sees in the file written today: the same stats at the same place, the tail after
     them, and nothing it reads moved (2.14.3 and 2.13 both stop at the tail) */
  if (memcmp(out + 8 + 16, st, n * sizeof(sw_stat)) != 0 || memcmp(out + 8 + 16 + n * sizeof(sw_stat), "SEQ1", 4) != 0 ||
      memcmp(out + 8 + 16 + n * sizeof(sw_stat) + 8, "PRF4", 4) != 0) {
    printf("  the stats or the tail moved: an older SWIRL would lose the favourites\n");
    return 1;
  }
  /* the file cut after PRF4 (what a 2.15 or 2.16 menu writes back) reads as a version 4 file with the
     2.17 settings at their defaults */
  {
    sw_prefs p4;
    sw_stat st4[SW_SAVE_MAX_STATS];
    int n4 = 0, layout4 = 0;
    uint32_t seq4 = 0;
    if (sw_save_parse(out, 8 + 16 + n * (int)sizeof(sw_stat) + 16, &p4, st4, &n4, &layout4, &seq4) != 0 || n4 != n ||
        layout4 != SW_SAVE_LAYOUT_V4 || p4.logo != p.logo || p4.lang != p.lang || p4.pic_dim != 4 || p4.picture != 0) {
      printf("  the file without its PRF5 block does not read as a version 4 file\n");
      return 1;
    }
  }
  /* the file cut at the tail (what an older version would write back) still reads, with the new settings at
     their defaults */
  sw_prefs p3;
  sw_stat st3[SW_SAVE_MAX_STATS];
  int n3 = 0, layout3 = 0;
  uint32_t seq3 = 0;
  if (sw_save_parse(out, 8 + 16 + n * (int)sizeof(sw_stat) + 8, &p3, st3, &n3, &layout3, &seq3) != 0 || n3 != n ||
      layout3 != SW_SAVE_LAYOUT_V3 || seq3 != seq + 1 || memcmp(st3, st, n * sizeof(sw_stat)) != 0 || p3.logo != 0) {
    printf("  the file without its PRF4 block does not read as a version 3 file\n");
    return 1;
  }
  return 0;
}

int main(int argc, char **argv) {
  int fail = 0;
  for (int i = 1; i < argc; i++) fail |= check(argv[i]);
  if (!fail) printf("save check: %d files pass\n", argc - 1);
  return fail;
}
