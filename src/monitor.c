#include <stdlib.h>
#include <raylib.h>

#include "global.h"

#define WINDOW_SCALE 2          // 240x320 -> 480x640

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
  if (!IsWindowReady()) monitor_open();
  if (WindowShouldClose()) exit(ERR_OK);

  UpdateTexture(screen, avm.vram);

  BeginDrawing();
    ClearBackground(BLACK);
    DrawTextureEx(screen, (Vector2){ 0, 0 }, 0.0f, WINDOW_SCALE,
                (Color){ 255, 255, 255, 255 });   // no tint
  EndDrawing();
}
