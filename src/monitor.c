#include <stdlib.h>
#include <raylib.h>

#include "global.h"

static Texture2D screen = { 0 };

static void monitor_close(void)
{
  UnloadTexture(screen);
  CloseWindow();
}

static void monitor_open(void)
{
  InitWindow(SCREEN_W * WINDOW_SCALE, SCREEN_H * WINDOW_SCALE, "AVM");
  SetTargetFPS(TARGET_FPS);

  Image img = {
    .data    = avm.vram,
    .width   = SCREEN_W,
    .height  = SCREEN_H,
    .mipmaps = 1,
    .format  = PIXELFORMAT_UNCOMPRESSED_R5G6B5,
  };
  screen = LoadTextureFromImage(img);
  atexit(monitor_close);
}

static void display(void)
{
  if(!IsWindowReady()) monitor_open();
  if(WindowShouldClose()) exit(ERR_OK);

  static double last = 0;
  static u16 prev = 0;
  static int fps = 0;
  double now = GetTime();
  if(now - last >= 1.0) {
    u16 cur = avm.vram[1][0];
    fps = (int)((u16)(cur - prev) / (now - last) + 0.5);
    prev = cur;
    last = now;
  }

  UpdateTexture(screen, avm.vram);

  BeginDrawing();
    ClearBackground(BLACK);
    DrawTextureEx(screen, (Vector2){ 0, 0 }, 0.0f, WINDOW_SCALE, WHITE);
    DrawText(TextFormat("FPS %d", fps), 8, 8, 20, WHITE);
  EndDrawing();
}
