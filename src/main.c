#include <string.h>
#include <errno.h>
#include <libgen.h>
#include <math.h>
#include <stdio.h>
#include <time.h>
#include <sys/stat.h>

#ifdef __ANDROID__
#include <limits.h>
#include <android_native_app_glue.h>
struct android_app *GetAndroidApp(void);
#endif // __ANDROID__

#define ARRLEN(arr) ( sizeof((arr)) / sizeof((arr)[0]) )

#include "romset.c"
#include "cpu.c"

#define BOX    44    // frame is BOX x BOX pixels
#define FRAMES 32    // frames per full turn
#define RADIUS 21.5  //
#define CODE   48    // number of instructions, data starts here
#define SCALE  5
#define SIDE   (BOX * SCALE)
#define PUT    ENCODE_REG3(OP_STV, R0, R1, R3), ENCODE_ADDI(R1, R1, 1)
#define ORIGIN ((SCREEN_H - SIDE) / 2 * SCREEN_W + (SCREEN_W - SIDE) / 2)

// read as LE
static u16 read_rom(FILE *fp, u16 *rom, u16 max)
{
  u16 n = 0;
  int lo, hi;
  while (n < max && (lo = fgetc(fp)) != EOF && (hi = fgetc(fp)) != EOF)
    rom[n++] = (u16)(lo | hi << 8);
  return n;
}

static double edge(const double *a, const double *b, double x, double y)
{
  return (b[0] - a[0]) * (y - a[1]) - (b[1] - a[1]) * (x - a[0]);
}

static u16 pixel(double v[3][2], double x, double y)
{
  double area = edge(v[0], v[1], v[2][0], v[2][1]);
  double r    = edge(v[1], v[2], x, y) / area;
  double g    = edge(v[2], v[0], x, y) / area;
  double b    = edge(v[0], v[1], x, y) / area;
  if(r < 0 || g < 0 || b < 0) return 0;
  return RGB565((int)(r * 255), (int)(g * 255), (int)(b * 255));
}

int main(int argc, char **argv)
{
#if 0
  // DO NOT DELETE THIS!!!!
  u16 rom19[] = {
    ENCODE_IMM8(OP_MOV, R1, 200),
    ENCODE_IMM8(OP_MOV, R2, 100),
    ENCODE_IMM8(OP_MOV, R3, 0x1F),
    ENCODE_STVP(        R1, R2, R3),
    ENCODE_LDVP(        R0, R1, R2),
    ENCODE_SYS(SEXT),
  }; (void)rom19;

  u16 rom18[] = {
    ENCODE_IMM8(OP_MOV, R0, 0x43),
    ENCODE_IMM8(OP_MOV, R1, 0x45),
    ENCODE_IMM8(OP_MOV, R2, 0x0000),
    ENCODE_STBL(        R2, R0),
    ENCODE_STBH(        R2, R1),
  }; (void)rom18;

  // call from other from rom
  // add8(N: R2), returns to rom 0 at address in R7
  u16 rom17[] = {
    ENCODE_ADDI(R2, R2, 8),
    ENCODE_IMM8(OP_MOV, R0, 0),            // rom 0
    ENCODE_REG2(OP_MOV, R1, R7),           // return address
    ENCODE_SYS(SLDR),
  }; (void)rom17;

  u16 rom16[] = {
    ENCODE_IMM8(OP_MOV, R2, 10),
    ENCODE_IMM8(OP_LEA, R7, 3),    // R7 = address 5
    ENCODE_IMM8(OP_MOV, R0, 1),    // rom 1
    ENCODE_IMM8(OP_MOV, R1, 0),    // br 0x0000 ( add8 )
    ENCODE_SYS(SLDR),

    ENCODE_REG2(OP_MOV, R0, R2),   // R2 = 18 here
    ENCODE_SYS(SEXT),
  }; (void)rom16;

  u16 triangle32[CODE + FRAMES * BOX * BOX] = { 0 };
  u16 triangle16[CODE + FRAMES * BOX * BOX] = { 0 };

  const u16 code[CODE] = {
    /*  0 */ ENCODE_IMM8(OP_LEA, R2, CODE - 1),      // R2 = first frame
    /*  1 */ ENCODE_IMM8(OP_MOV, R6, FRAMES),
    /*  2 */ ENCODE_IMM8(OP_MOV, R1, ORIGIN >> 8),   // R1 = VRAM address
    /*  3 */ ENCODE_SHLI(        R1, R1, 8),
    /*  4 */ ENCODE_IMM8(OP_MOV, R0, ORIGIN & 0xFF),
    /*  5 */ ENCODE_ADDR(        R1, R1, R0),
    /*  6 */ ENCODE_IMM8(OP_MOV, R0, 0),
    /*  7 */ ENCODE_IMM8(OP_MOV, R5, BOX),
    /*  8 */ ENCODE_IMM8(OP_MOV, R7, SCALE),          // repeat each row
    /*  9 */ ENCODE_IMM8(OP_MOV, R4, BOX),
    /* 10 */ ENCODE_LDP(         R3, R2),             // pixel from ROM
    /* 11 */ PUT, PUT, PUT, PUT, PUT,                 // 11..20: SCALE times
    /* 21 */ ENCODE_ADDI(        R2, R2, 1),
    /* 22 */ ENCODE_SUBI(        R4, R4, 1),
    /* 23 */ ENCODE_IMM8(OP_BNZ, R4, 14),             // to 10
    /* 24 */ ENCODE_ADDI(        R1, R1, SCREEN_W - SIDE),
    /* 25 */ ENCODE_SUBI(R2, R2, 8), ENCODE_SUBI(R2, R2, 8),   // rewind 44
    /* 26 */ ENCODE_SUBI(R2, R2, 8), ENCODE_SUBI(R2, R2, 8),
    /* 27 */ ENCODE_SUBI(R2, R2, 8), ENCODE_SUBI(R2, R2, 4),
    /* 28 */ ENCODE_SUBI(R7, R7, 1),
    /* 29 */ ENCODE_IMM8(OP_BNZ, R7, 24),                      // to 9
    /* 30 */ ENCODE_ADDI(R2, R2, 22), ENCODE_ADDI(R2, R2, 22), // next row
    /* 31 */ ENCODE_SUBI(R5, R5, 1),
    /* 32 */ ENCODE_IMM8(OP_BNZ, R5, 29),                      // to 8
    /* 33 */ ENCODE_IMM8(OP_MOV, R4, 2),                       // delay
    /* 34 */ ENCODE_IMM8(OP_MOV, R5, 195),
    /* 35 */ ENCODE_SHLI(R5, R5, 8),
    /* 36 */ ENCODE_SUBI(R5, R5, 1),
    /* 37 */ ENCODE_IMM8(OP_BNZ, R5, 2),
    /* 38 */ ENCODE_SUBI(R4, R4, 1),
    /* 39 */ ENCODE_IMM8(OP_BNZ, R4, 6),
    /* 40 */ ENCODE_SUBI(R6, R6, 1),
    /* 41 */ ENCODE_IMM8(OP_BIZ, R6, 1),
    /* 42 */ ENCODE_BWL(-45),                                  // next frame (2)
    /* 43 */ ENCODE_BWL(-48),
  }; (void)triangle32; (void)triangle16;

  // Video
  size_t n = 0;
  for (; n < CODE; n++) triangle32[n] = code[n];

  for (int f = 0; f < FRAMES; f++) {
    double v[3][2];
    for (int k = 0; k < 3; k++) {
      // y points down, so a growing angle turns clockwise
      double a = 2 * acos(-1) * ((double)f / FRAMES + k / 3.0 - 0.25);
      v[k][0] = BOX / 2.0 + RADIUS * cos(a);
      v[k][1] = BOX / 2.0 + RADIUS * sin(a);
    }
    for (int y = 0; y < BOX; y++)
      for (int x = 0; x < BOX; x++)
        triangle32[n++] = pixel(v, x + 0.5, y + 0.5);
  }

  u16 rom14[] = {
    ENCODE_IMM8(OP_MOV, R0, DNUM),
    ENCODE_SYS(SINT),                  // R1 = first number
    ENCODE_IMM8(OP_BIZ, R0, 1),        // ok: skip exit
    ENCODE_SYS(SEXT),                  // error: exit with status in R0
    ENCODE_REG2(OP_MOV, R2, R1),       // keep it in R2

    ENCODE_IMM8(OP_MOV, R0, DNUM),
    ENCODE_SYS(SINT),                  // R1 = second number
    ENCODE_IMM8(OP_BIZ, R0, 1),
    ENCODE_SYS(SEXT),
    ENCODE_ADDR(        R1, R2, R1),   // R1 = R2 + R1

    ENCODE_IMM8(OP_MOV, R0, DNUM),
    ENCODE_SYS(SDMP),
    ENCODE_IMM8(OP_MOV, R0, DCHR),
    ENCODE_IMM8(OP_MOV, R1, '\n'),
    ENCODE_SYS(SDMP),
    ENCODE_IMM8(OP_MOV, R0, 0),
    ENCODE_SYS(SEXT),
  }; (void)rom14;

  u16 hello[] = {
    ENCODE_IMM8(OP_LEA, R2, 8),       // R2 = addr of string (index 9)
    ENCODE_IMM8(OP_MOV, R0, DCHR),
    ENCODE_LDP(         R1, R2),      // R1 = *R2
    ENCODE_IMM8(OP_BIZ, R1, 3),       // '\0' -> to 7
    ENCODE_SYS(SDMP),
    ENCODE_ADDI(        R2, R2, 1),
    ENCODE_BWL(-5),                   // goto 2
    ENCODE_IMM8(OP_MOV, R0, 0),
    ENCODE_SYS(SEXT),

    CH2('H','e'),
    CH2('l','l'),
    CH2('o',','),
    CH2(' ','W'),
    CH2('o','r'),
    CH2('l','d'),
    CH2('!','\n'), 0,
  }; (void)hello;

  u16 line[] = {
    // setup
    ENCODE_IMM8(OP_LEA, R0, 12+0),
    ENCODE_IMM8(OP_MOV, R1, 0   ),   // R1 = first pixel in VRAM
    ENCODE_LDP(         R2, R0  ),
    ENCODE_IMM8(OP_MOV, R3, 0   ),

    // loop
    ENCODE_IMM8(OP_MOV, R4, 0),
    ENCODE_IMM8(OP_MOV, R5, SCREEN_W),
    ENCODE_LTH(         R6, R4, R5),
    ENCODE_IMM8(OP_BIZ, R6, 4),
    ENCODE_REG3(OP_STV, R3, R1, R2),    // vram[R3][R1] = R2
    ENCODE_ADDI(        R1, R1, 1),     // R1++
    ENCODE_ADDI(        R4, R4, 1),     // R4++
    ENCODE_BWL(                -6),
    ENCODE_BWL(                -1),

    ARED, AGREEN, ABLUE,
  }; (void)line;

  u16 dot[] = {
    ENCODE_IMM8(OP_LEA, R0, 5+0),  // R0 = address of array of color
    ENCODE_IMM8(OP_MOV, R1, 0),
    ENCODE_LDP(         R2, R0),
    ENCODE_IMM8(OP_MOV, R3, 0),

    ENCODE_REG3(OP_STV, R3, R1, R2),
    ENCODE_BWL(             -1),  // invinite loop

    ARED, AGREEN, ABLUE,
  }; (void)dot;

  u16 rom10[] = {
    ENCODE_IMM8(OP_MOV, R0,     DNUM),
    ENCODE_IMM8(OP_NOT, R1,     0x0),  // MAX_U16 = 65535
    ENCODE_SYS(SDMP),
    ENCODE_BWL(                 0x7),

    ENCODE_IMM8(OP_NOT, R1,     0x0),

    ENCODE_IMM8(OP_MOV, R0,     DNUM),
    ENCODE_IMM8(OP_MOV, R1,     0xFF),  // MAX_U8 = 255
    ENCODE_SYS(SDMP),
    ENCODE_BWL(                 0x2),
    ENCODE_IMM8(OP_MOV, R0,     0x0),
    ENCODE_SYS(SEXT),

    ENCODE_IMM8(OP_MOV, R0,     DCHR),
    ENCODE_IMM8(OP_MOV, R1,     10),
    ENCODE_SYS(SDMP),
    ENCODE_RET(),
  }; (void)rom10;

  u16 rom9[] = {
    ENCODE_IMM8(OP_NOT, R0, 67), // 65468
  }; (void)rom9;

  u16 rom8[] = {
    ENCODE_IMM8(OP_MOV, R0, 'H'),
    ENCODE_IMM8(OP_MOV, R1, 'H'),
    ENCODE_NQL(        R2, R1, R0), // R2 = ( R1 != R0 ) : 0
  }; (void)rom8;

  u16 rom7[] = {
    ENCODE_IMM8(OP_MOV, R0, 'H'),
    ENCODE_IMM8(OP_MOV, R1, 'H'),
    ENCODE_EQL(        R2, R1, R0), // R2 = ( R1 == R0 ) : 1
  }; (void)rom7;

  u16 rom6[] = {
    ENCODE_IMM8(OP_MOV, R0, 10),
    ENCODE_IMM5(OP_AND, R2, R0, 11), // 10
  }; (void)rom6;

  u16 rom5[] = {
    ENCODE_IMM8(OP_MOV, R0, 10),
    ENCODE_ADDI(        R2, R0, 5), // 15
  }; (void)rom5;

  u16 rom4[] = {
    ENCODE_IMM8(OP_MOV, R0, 1),
    ENCODE_MULR(       R2, R0, R1), // 0
  }; (void)rom4;

  u16 rom3[] = {
    ENCODE_IMM8(OP_MOV, R0, 10),
    ENCODE_ADDI(        R2, R0, 5), // 15
    ENCODE_MULI(        R3, R0, 5), // 50
    ENCODE_SUBI(        R4, R0, 5), // 5
    ENCODE_DIVI(        R5, R0, 5), // 2
  }; (void)rom3;

  u16 rom2[] = {
    ENCODE_IMM8(OP_MOV, R0, 10),
    ENCODE_IMM8(OP_MOV, R1, 5),
    ENCODE_REG3(OP_AND, R2, R0, R1), // 0
    ENCODE_XOR(        R3, R0, R1), // 15
    ENCODE_NAND(       R4, R0, R1), // 65535
    ENCODE_NXOR(       R5, R0, R1), // 65520
  }; (void)rom2;

  u16 rom1[] = {
    /*          */ ENCODE_IMM8(OP_MOV, R0, 2),          // L    = 2
    /*          */ ENCODE_IMM8(OP_MOV, R1, 10),         // R    = 10
    /*          */ ENCODE_IMM8(OP_MOV, R2, 0),          // N    = 0
    /*  ┌─———⟨  */ ENCODE_BWL(            0x08),       // call MUL
    /*  │       */
    /*  │       */ ENCODE_IMM8(OP_MOV, R0, 64),
    /*  │       */ ENCODE_REG2(OP_MOV, R1, R2),
    /*  │       */ ENCODE_IMM8(OP_MOV, R2, 0),          // 64 KiB
    /*  │────⟨  */ ENCODE_BWL(            0x04),
    /*  │       */
    /*  │       */ // 2*10*64=1280
    /*  │       */
    /*  │       */ ENCODE_REG2(OP_MOV, R1, R2),
    /*  │       */ ENCODE_BWL(            0x6),
    /*  │       */ ENCODE_IMM8(OP_MOV, R0, 0),
    /*  │       */ ENCODE_SYS(SEXT),
    /*  │       */
    /*  │       */
    /*  │       */
    /*  │       */
    /*  │       */
    /*  │       */ // MUL ( L: R0, R: R1, OUT: R2 )
    /*  └────⟩  */ // ENCODE_IMM8(OP_MOV, R3, 1),      // R3 = 1
    /*          */
    /*          */
    /*  ┌───-⟩  */ ENCODE_SUBI(        R0, R0,  1), // R0 -= R3
    /*  │       */ ENCODE_ADDR(        R2, R2, R1), // R2 +  R1
    /*  │       */
    /*  └────⟨  */ ENCODE_IMM8(OP_BNZ, R0,   0x03),   // go back 2 times if R0 : if ( R0 != 0 ) pc - 0x02
    /*          */ ENCODE_RET(),
    /*          */
    /*          */ // putnumln ( N: R1 )
    /*          */ ENCODE_IMM8(OP_MOV, R0, DNUM),
    /*          */ ENCODE_SYS(SDMP),
    /*          */ ENCODE_IMM8(OP_MOV, R0, DCHR),
    /*          */ ENCODE_IMM8(OP_MOV, R1, 0xA),    // '\n'
    /*          */ ENCODE_SYS(SDMP),
    /*          */ ENCODE_RET(),
  }; (void)rom1;

  (void)argc;
  (void)argv;
  (void)read_rom;
  (void)dump;
  (void)romset_load;

#define INIT_ROM(_rom)                                \
  u16 rom[MAX_ROM_SIZE] = { 0 };                      \
  u16 rom_size = sizeof(_rom) / sizeof((_rom)[0]);    \
  memcpy(rom, _rom, sizeof(_rom));

#define DUMP_ROM(rom) dump("example/" #rom ".rom", rom, rom_size)

  INIT_ROM(rom19);
  DUMP_ROM(rom19);

  bool is_gui    = true;
  bool is_poison = false;

  u16 *roms_data[] = { rom };
  u16 roms_size[]  = { rom_size };

  u8 err_code = run_rom(roms_data, roms_size, ARRLEN(roms_data), is_gui, is_poison);

  LOGI("VM exiting with code %d", err_code);

  return 0;

#else
  static char out[4096];
  setvbuf(stdout, out, _IOFBF, sizeof out);

#if defined(__ANDROID__)

  struct android_app *app = GetAndroidApp();

  const char *external_files_dir = app->activity->externalDataPath;
  const char *internal_files_dir = app->activity->internalDataPath;
  const char romset_path[PATH_MAX] = { 0 };
  snprintf((char*)romset_path, sizeof(romset_path), "%s/game/", external_files_dir);

  struct stat st;
  if (stat(romset_path, &st) == 0 && S_ISDIR(st.st_mode)) {
    RomSet set = { 0 };
    if (!romset_load(romset_path, &set)) return 1;
    // Android default is gui and without poison
    u8 err_code =  run_rom(set.rom_data, set.rom_size, set.rom_count, true, false);
    LOGI("VM exiting with code %d", err_code);
    return 0;
  } else {
    InitWindow(SCREEN_W, SCREEN_H, "AVM");
    SetTargetFPS(TARGET_FPS);

    const char *msg = "No romset found :(";
    int fontSize = 15;
    int x = (SCREEN_W - MeasureText(msg, fontSize)) / 2;
    int y = (SCREEN_H - fontSize) / 2;

    while (!WindowShouldClose()) {
      BeginDrawing();
      ClearBackground(BLACK);
      DrawText(msg, x, y, fontSize, WHITE);
      EndDrawing();
    }

    CloseWindow();
    return 0;
  }

  (void)argc;
  (void)argv;
  (void)dump;
  (void)pixel;
  (void)read_rom;
  (void)internal_files_dir;

#elif defined(__linux)
  const char *program_name = basename(argv[0]);
  if (argc < 2) {
    fprintf(stderr,
        "Usage: %s <ROM> [OPTIONS]\n"
        "\n"
        "Arguments:\n"
        "  <ROM>    a .rom file or a ROM set directory\n"
        "\n"
        "Options:\n"
        "  --gui       open a window for graphics output\n"
        "  --poison    adding a garbage data to the VM state to simulate a real hardware\n",
        program_name);
    return 1;
  }

  const char *GUI_FLAG    = "--gui";
  const char *POISON_FLAG = "--poison";
  const char *ROM_PATH    = argv[1];
  bool is_gui    = false;
  bool is_poison = false;
  bool is_romset = false;
  u8   err_code  = ERR_OK;
  struct stat st = { 0 };

  for(int i = 2; i < argc; ++i) {
         if(strcmp(argv[i], GUI_FLAG)    == 0) { is_gui    = true;                              }
    else if(strcmp(argv[i], POISON_FLAG) == 0) { is_poison = true;                              }
    else                                       { LOGE("Unknown Options %s", argv[i]); return 1; }
  }

  if(stat(ROM_PATH, &st) == 0 && S_ISDIR(st.st_mode)) is_romset = true;

  if(is_romset) {
    RomSet set = { 0 };
    if (!romset_load(ROM_PATH, &set)) return 1;
    err_code = run_rom(set.rom_data, set.rom_size, set.rom_count, is_gui, is_poison);
  } else {
    FILE *fp = fopen(ROM_PATH, "rb");

    if(fp == NULL) {
      fprintf(stderr, "%s: failed to open %s : %s\n", program_name, ROM_PATH, strerror(errno));
      return 1;
    }

    u16 rom[MAX_ROM_SIZE] = { 0 };
    u16 rom_size = read_rom(fp, rom, MAX_ROM_SIZE - 1);
    u16 *roms[]     = { rom      };
    u16 roms_size[] = { rom_size };

    err_code = run_rom(roms, roms_size, ARRLEN(roms_size), is_gui, is_poison);

    fclose(fp);
  }

  LOGI("VM exiting with code %d", err_code);
  return err_code;

  (void)dump;
  (void)pixel;
#else
#error "unsupported OS"
#endif // __ANDROID__
#endif // 0
}
