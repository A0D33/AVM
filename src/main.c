#include <errno.h>
#include <libgen.h>

#include "cpu.c"

static void dump(const char *dumpPath, void *data, size_t dataSize)
{
  FILE *fp = fopen(dumpPath, "wb");
  if(fp == NULL) return;

  fwrite(data, 1, dataSize, fp);

  fclose(fp);
}

// read as LE
static u16 read_rom(FILE *fp, u16 *rom, u16 max)
{
  u16 n = 0;
  int lo, hi;
  while (n < max && (lo = fgetc(fp)) != EOF && (hi = fgetc(fp)) != EOF)
    rom[n++] = (u16)(lo | hi << 8);
  return n;
}

int main(int argc, char **argv)
{
#if 0
#define RED  ( RGB565(255, 0, 0) >> 8 )
  // DO NOT DELETE THIS!!!!
  u16 rom12[] = {
      // setup
      ENCODE_IM8(OP_MOV, R1, 0),                // R1 = first pixel in VRAM
      ENCODE_IM8(OP_MOV, R2, 16),
      ENCODE_MUL(        R2, R2, R2),           // R2 = 256
      ENCODE_IM8(OP_MOV, R3, RED),
      ENCODE_MUL(        R3, R3, R2),           // R3 = 0xF800 ( RED )

      // loop
      ENCODE_IM8(OP_MOV, R4, 0),
      ENCODE_IM8(OP_MOV, R5, 80),
      ENCODE_LTH(R6, R4, R5),
      ENCODE_IM8(OP_BIZ, R6, 4),
      ENCODE_RE2(OP_STV, R1, R3),               // vram[R1] = RED
      ENCODE_IM5(OP_ADD, R1, R1, 1),
      ENCODE_IM5(OP_ADD, R4, R4, 1),
      ENCODE_BWL(-6),
  }; (void)rom12;

  u16 rom11[] = {
      ENCODE_IM8(OP_MOV, R1, 0),        // R1 = first pixel in VRAM
      ENCODE_IM8(OP_MOV, R2, 16),
      ENCODE_MUL(        R2, R2, R2),   // R2 = 256
      ENCODE_IM8(OP_MOV, R3, RED),
      ENCODE_MUL(        R3, R3, R2),   // R3 = 0xF800 ( RED )
      ENCODE_RE2(OP_STV, R1, R3),       // vram[R1] = R3
  }; (void)rom11;

  u16 rom10[] = {
    ENCODE_IM8(OP_MOV, R0,     DNUM),
    ENCODE_IM8(OP_NOT, R1,     0x0),  // MAX_U16 = 65535
    ENCODE_SYS(SDMP),
    ENCODE_BWL(                0x7),

    ENCODE_IM8(OP_NOT, R1,     0x0),

    ENCODE_IM8(OP_MOV, R0,     DNUM),
    ENCODE_IM8(OP_MOV, R1,     0xFF),  // MAX_U8 = 255
    ENCODE_SYS(SDMP),
    ENCODE_BWL(                0x2),
    ENCODE_IM8(OP_MOV, R0,     0x0),
    ENCODE_SYS(SEXT),

    ENCODE_IM8(OP_MOV, R0,     DCHR),
    ENCODE_IM8(OP_MOV, R1,     10),
    ENCODE_SYS(SDMP),
    ENCODE_RET(),
  }; (void)rom10;

  u16 rom9[] = {
    ENCODE_IM8(OP_NOT, R0, 67), // 65468
  }; (void)rom9;

  u16 rom8[] = {
    ENCODE_IM8(OP_MOV, R0, 'H'),
    ENCODE_IM8(OP_MOV, R1, 'H'),
    ENCODE_NQL(        R2, R1, R0), // R2 = ( R1 != R0 ) : 0
  }; (void)rom8;

  u16 rom7[] = {
    ENCODE_IM8(OP_MOV, R0, 'H'),
    ENCODE_IM8(OP_MOV, R1, 'H'),
    ENCODE_EQL(        R2, R1, R0), // R2 = ( R1 == R0 ) : 1
  }; (void)rom7;

  u16 rom6[] = {
    ENCODE_IM8(OP_MOV, R0, 10),
    ENCODE_IM5(OP_AND, R2, R0, 11), // 10
  }; (void)rom6;

  u16 rom5[] = {
    ENCODE_IM8(OP_MOV, R0, 10),
    ENCODE_IM5(OP_ADD, R2, R0, 5), // 15
  }; (void)rom5;

  u16 rom4[] = {
    ENCODE_IM8(OP_MOV, R0, 1),
    ENCODE_MUL(        R2, R0, R1), // 0
  }; (void)rom4;

  u16 rom3[] = {
    ENCODE_IM8(OP_MOV, R0, 10),
    ENCODE_IM8(OP_MOV, R1, 5),
    ENCODE_RE3(OP_ADD, R2, R0, R1), // 15
    ENCODE_MUL(        R3, R0, R1), // 50
    ENCODE_SUB(        R4, R0, R1), // 5
    ENCODE_DIV(        R5, R0, R1), // 2
  }; (void)rom3;

  u16 rom2[] = {
    ENCODE_IM8(OP_MOV, R0, 10),
    ENCODE_IM8(OP_MOV, R1, 5),
    ENCODE_RE3(OP_AND, R2, R0, R1), // 0
    ENCODE_XOR(        R3, R0, R1), // 15
    ENCODE_NAND(       R4, R0, R1), // 65535
    ENCODE_NXOR(       R5, R0, R1), // 65520
  }; (void)rom2;

  u16 rom1[] = {
    /*          */ ENCODE_IM8(OP_MOV, R0, 2),          // L    = 64
    /*          */ ENCODE_IM8(OP_MOV, R1, 255),        // R    = 255
    /*          */ ENCODE_RE3(OP_ADD, R1, R1, R1),     // R    = R + R
    /*          */ ENCODE_IM5(OP_ADD, R1, R1, 2),      // R    = R + 2
    /*          */ ENCODE_IM8(OP_MOV, R2, 0),          // N    = 0
    /*  ┌─———⟨  */ ENCODE_BWL(            0x04),       // call MUL
    /*  │       */
    /*  │       */ ENCODE_IM8(OP_MOV, R0, 64),
    /*  │       */ ENCODE_RE2(OP_MOV, R1, R2),
    /*  │       */ ENCODE_IM8(OP_MOV, R2, 0),          // 64 KiB
    /*  │────⟨  */ ENCODE_BWL(            0x00),
    /*  │       */
    /*  │       */ // ENCODE_IM8(OP_MOV, R0, 0),
    /*  │       */ // ENCODE_SYS(SEXT),
    /*  │       */
    /*  │       */
    /*  │       */
    /*  │       */
    /*  │       */
    /*  │       */ // MUL ( L: R0, R: R1, OUT: R2 )
    /*  └────⟩  */ ENCODE_IM8(OP_MOV, R3, 1),      // R3 = 1
    /*          */
    /*          */
    /*  ┌───-⟩  */ ENCODE_SUB(        R0, R0, R3), // R0 -= R3
    /*  │       */ ENCODE_RE3(OP_ADD, R2, R2, R1), // R2 +  R1
    /*  │       */
    /*  └────⟨  */ ENCODE_IM8(OP_BNZ, R0, 0x02),   // go back 2 times if R0 : if ( R0 != 0 ) pc - 0x02
    /*          */ ENCODE_RET(),
    /*          */
  }; (void)rom1;

  (void)argc;
  (void)argv;
  (void)read_rom;

#define INIT_ROM(_rom)                  \
  u16 rom[MAX_ROM_SIZE] = { 0 };        \
  u16 rom_size          = sizeof(_rom); \
  memcpy(rom, _rom, rom_size);

#define DUMP_ROM(rom) dump(#rom ".rom", rom, rom_size)

  INIT_ROM(rom12);
  DUMP_ROM(rom12);

  bool always_display = true;

  u8 err_code = run_rom(rom, rom_size, always_display);

  LOGI("VM exiting with code %d", err_code);

  return 0;

#else
  if(argc < 2) {
    fprintf(stderr, "Usage: %s <rom-path.rom> [ --always-display ]\n", basename(argv[0]));
    return 1;
  }

  const char *rom_path = argv[1];
  bool always_display  = argc > 2 && strcmp(argv[2], "--always-display") == 0;

  FILE *fp = fopen(rom_path, "rb");
  if(fp == NULL) {
    LOGE("failed to open %s : %s", rom_path, strerror(errno));
    return 1;
  }

  u16 rom[MAX_ROM_SIZE] = { 0 };
  u16 rom_size = read_rom(fp, rom, MAX_ROM_SIZE);
  u8  err_code = run_rom (rom, rom_size, always_display);

  fclose(fp);

  // for (u8 r = 0; r < 5; ++r) LOGI("R%d = %d", r, cpu[r]);
  return err_code;
#endif // 0
}
