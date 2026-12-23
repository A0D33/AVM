#include <time.h>
#include "global.h"

static void rgb888(u16 p, int *r, int *g, int *b)
{
  *r = ((p >> 11) & 0x1F) * 255 / 31;
  *g = ((p >> 5)  & 0x3F) * 255 / 63;
  *b = ( p        & 0x1F) * 255 / 31;
}

static char frame[SCREEN_H / 2 * SCREEN_W * 40 + SCREEN_H];

static void display(void)
{
  const u16 *vram = &mem[VRAM_START];
  char *out = frame;

  out += sprintf(out, "\x1b[H");

  for (int y = 0; y < SCREEN_H; y += 2) {
    int last_r1 = -1, last_g1 = -1, last_b1 = -1;
    int last_r2 = -1, last_g2 = -1, last_b2 = -1;

    for (int x = 0; x < SCREEN_W; ++x) {
      int r1, g1, b1, r2, g2, b2;

      rgb888(vram[y * SCREEN_W + x], &r1, &g1, &b1);
      rgb888(vram[(y + 1) * SCREEN_W + x], &r2, &g2, &b2);

      if (r1 != last_r1 || g1 != last_g1 || b1 != last_b1 ||
          r2 != last_r2 || g2 != last_g2 || b2 != last_b2) {

        out += sprintf(out,
            "\x1b[38;2;%d;%d;%dm"
            "\x1b[48;2;%d;%d;%dm",
            r1, g1, b1, r2, g2, b2);

        last_r1 = r1;
        last_g1 = g1;
        last_b1 = b1;
        last_r2 = r2;
        last_g2 = g2;
        last_b2 = b2;
      }

      *out++ = '\xE2';
      *out++ = '\x96';
      *out++ = '\x80';
    }

    out += sprintf(out, "\x1b[0m\n");
  }

  fwrite(frame, 1, out - frame, stdout);
  fflush(stdout);
}
