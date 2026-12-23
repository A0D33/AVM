#include <stdio.h>
#include <string.h>
#include "global.h"

static char frame[SCREEN_H / 2 * SCREEN_W * 50 + 64];
static u16 prev[SCREEN_H * SCREEN_W];

static char *put_num(char *o, unsigned v)
{
  if (v >= 100) *o++ = '0' + v / 100;
  if (v >= 10)  *o++ = '0' + v / 10 % 10;
  *o++ = '0' + v % 10;
  return o;
}

static char *put_color(char *o, char layer, u16 p) /* '3'=fg, '4'=bg */
{
  *o++ = '\x1b'; *o++ = '['; *o++ = layer;
  memcpy(o, "8;2;", 4); o += 4;
  o = put_num(o, ((p >> 11) & 31) * 255 / 31); *o++ = ';';
  o = put_num(o, ((p >> 5) & 63) * 255 / 63);  *o++ = ';';
  o = put_num(o, (p & 31) * 255 / 31);         *o++ = 'm';
  return o;
}

static void display(void)
{
  static int first = 1;
  const u16 *vram = &ram[VRAM_START];
  char *out = frame;
  int fg = -1, bg = -1;

  out += sprintf(out, "\x1b[?2026h"); /* anti-tearing */

  for (int y = 0; y < SCREEN_H; y += 2) {
    int cursor = -1;
    for (int x = 0; x < SCREEN_W; ++x) {
      int i = y * SCREEN_W + x;
      u16 top = vram[i], bot = vram[i + SCREEN_W];

      if (!first && top == prev[i] && bot == prev[i + SCREEN_W])
        continue;
      prev[i] = top;
      prev[i + SCREEN_W] = bot;

      if (x != cursor)
        out += sprintf(out, "\x1b[%d;%dH", y / 2 + 1, x + 1);
      if (top != fg) out = put_color(out, '3', fg = top);
      if (bot != bg) out = put_color(out, '4', bg = bot);

      memcpy(out, "\xE2\x96\x80", 3); out += 3;
      cursor = x + 1;
    }
  }
  first = 0;

  out += sprintf(out, "\x1b[0m\x1b[?2026l");
  fwrite(frame, 1, out - frame, stdout);
  fflush(stdout);
}
