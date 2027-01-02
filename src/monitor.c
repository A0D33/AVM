#include <stdlib.h>
#include <raylib.h>

#include "global.h"

static Texture2D screen = { 0 };

static void monitor_close(void)
{
  if(!IsWindowReady()) return;
  UnloadTexture(screen);
  CloseWindow();
}

static void monitor_open(void)
{
  if(IsWindowReady()) return;
  SetTraceLogLevel(LOG_WARNING);
  InitWindow(SCREEN_W * WINDOW_SCALE, SCREEN_H * WINDOW_SCALE, "AVM");

  Image img = {
    .data    = avm.vram,
    .width   = SCREEN_W,
    .height  = SCREEN_H,
    .mipmaps = 1,
    .format  = PIXELFORMAT_UNCOMPRESSED_R5G6B5,
  };
  screen = LoadTextureFromImage(img);

  static bool monitor_atexit = false;
  if(!monitor_atexit) {
    atexit(monitor_close);
    monitor_atexit = true;
  }
}

static void display(void)
{
  if(!IsWindowReady()) monitor_open();
  if(WindowShouldClose()) exit(ERR_OK);

  UpdateTexture(screen, avm.vram);

  BeginDrawing();
    ClearBackground(BLACK);
    DrawTextureEx(screen, (Vector2){ 0, 0 }, 0.0f, WINDOW_SCALE, WHITE);
  EndDrawing();
}
