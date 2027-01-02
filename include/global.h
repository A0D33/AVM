#ifndef __GLOBAL_H__
#define __GLOBAL_H__

#include <stdbool.h>
#include <stdint.h>
#include <limits.h>
#include <assert.h>

typedef int8_t   s8;
typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

#define MAX_REGISTER 8

#define MAX_RAM_SIZE      (UINT16_MAX + 1) // UINT16_MAX is ( 65535 )
#define MAX_ROM_SIZE      MAX_RAM_SIZE
#define MAX_ROM_COUNT     10
#define START_ROM         0x000000

#define SCREEN_W          (240)
#define SCREEN_H          (320)
#define MAX_VRAM_COUNT    2
#define MAX_VRAM_SIZE     (SCREEN_W * SCREEN_H / MAX_VRAM_COUNT)
#define INS_PER_FRAME     3000000
#define TARGET_FPS        60
#define WINDOW_SCALE      2          // 240x320 -> 480x640

#define MAX_MRAM_SIZE     MAX_RAM_SIZE

static struct {
  u16 cpu [MAX_REGISTER];

  u16 rom [ MAX_ROM_COUNT][ MAX_ROM_SIZE];   // R-X
  u16 ram [ MAX_ROM_COUNT][ MAX_RAM_SIZE];   // RWX

  u16 vram[MAX_VRAM_COUNT][MAX_VRAM_SIZE];   // RW-
  u16 mram[         MAX_MRAM_SIZE       ];   // RW-

  u8  rc; // rom     counter
  u16 pc; // program counter
  u8  vc; // video   counter

  u16 *data;
  u32 words;

  u16  frames;
  bool frame_done;
  bool gfx_open;
  bool audio_open;
} avm = { 0 };

//             VRAM
//   * * * * * * * * * * * * *
// *                          *
// *                          *
// *                          *
// *                          *
// *           LOW            *
// *                          *
// *                          *
// *                          *
// *                          *
//   * * * * * * * * * * * * *
// *                          *
// *                          *
// *                          *
// *                          *
// *          HIGH            *
// *                          *
// *                          *
// *                          *
// *                          *
//   * * * * * * * * * * * * *
//

static_assert(MAX_RAM_SIZE  <= UINT16_MAX + 1,  "RAM bigger than 16 bit max");
static_assert(MAX_MRAM_SIZE <= UINT16_MAX + 1, "MRAM bigger than 16 bit max");
static_assert(MAX_VRAM_SIZE <= UINT16_MAX + 1, "VRAM bigger than 32 bit max");

typedef enum {
  OP_BWL = 0x0,  // Branch with link
  OP_MOV = 0x1,
  OP_ALU = 0x2,
  OP_NOT = 0x3,
  OP_AND = 0x4,
  OP_BNZ = 0x5,  // Branch if not zero
  OP_STR = 0x6,  // store RAM
  OP_LEA = 0x7,  // Load effective address ( Pointer )
  OP_LDR = 0x8,  // Load register ( Dereference )
  OP_BIZ = 0x9,  // Branch if zero
  OP_STV = 0xA,  // store VRAM ( Video RAM )
  OP_STM = 0xB,  // store MRAM ( Music RAM )

  // We still have 3 opcode left
  OP_SYS = 0xf,  // syscall
} Opcode;

// NOTE: I think it may be better not to standardize these error codes,
//       because there are actually too many of them. For consistency
//       and simplicity, we don't want to handle that many error codes.
typedef enum {
  ERR_OK = 0,
  ERR_BREAKPOINT,
  ERR_UNEXPECTED_ERROR,
  ERR_INVALID_OPCODE,
  ERR_INVALID_SYS_NUMBER,
  ERR_INVALID_DEV_NUMBER,
  ERR_INVALID_MODE,

  ERR_INVALID_DMP_FORMAT,
  ERR_INVALID_ADD_FLAG,
  ERR_INVALID_AND_FLAG,
  ERR_INVALID_NOT_FLAG,
  ERR_INVALID_SYS_FLAG,
  ERR_INVALID_STV_FLAG,
  ERR_INVALID_BWL_FLAG,
  ERR_INVALID_LDR_FLAG,
  ERR_INVALID_BIZ_FLAG,
  ERR_INVALID_LEA_FLAG,

  ERR_INVALID_MEMORY_ADDRESS,
  ERR_ROM_TO_LARGE,
} Error;

typedef enum {
  SDMP = 0x00,
  SBRK = 0x01,
  SEXT = 0x02,
  SINT = 0x03,
  SLDR = 0x04,
  STIM = 0x05,
  SPRT = 0x08,
  SDRD = 0x09,
  SBLT = 0x0A,
  SFIL = 0x0B,
  SDEV = 0x0C,
  SABL = 0x0D,
} SYS_Number;

typedef enum {
  DEV_GFX   = 0x0,
  DEV_AUDIO = 0x1,
} DEV_Type;

typedef enum {
  DNUM = 0x0,
  DCHR = 0x1,
  DHEX = 0x2,
} DMP_Format;

typedef enum {
  R0, R1, R2, R3, R4, R5, R6, R7,
} Register;

#define LR R7

typedef enum {
  M_IMM = 0x0,
  M_REG = 0x1,
} Mode;

#define ENCODE_HI(c)  ( ((c) & 0xFF) << 8 )
#define ENCODE_LO(c)  ( ((c) & 0xFF) << 0 )

#define DECODE_HI(c) ( ((c) >> 8) & 0xFF )
#define DECODE_LO(c) ( ((c) >> 0) & 0xFF )

#define CH2(a, b)  ( ENCODE_LO((a)) | ENCODE_HI((b)) )   // a = LO, b = HI


#define RGB565(r, g, b) ( (((r) >> 3 ) << 11) | (((g) >> 2 ) << 5) | ((b) >> 3 ) )

// NOTE: colors are 16-bit RGB565, but MOV imm only takes 8 bits.
//       Load them in two steps:
//         MOV  Rx, HI(color)
//         SHLI Rx, Rx, 8
//         MOV  Ry, LO(color)
//         ADD  Rx, Rx, Ry     // skip if LO(color) == 0
// NOTE: namespaced with A so its not collide with raylib color
#define ARED   RGB565(255,   0,   0)
#define AGREEN RGB565(  0, 255,   0)
#define ABLUE  RGB565(  0,   0, 255)
#define AWHITE RGB565(255, 255, 255)
#define ABLACK RGB565(   0,  0,   0)

#define ENCODE_SYS(sop)                  ( OP_SYS << 12 | M_IMM << 11 | ((sop) & 0xFF) << 3 )

#define ENCODE_IMM8(op, dst, imm8)       ( (op)   << 12 | M_IMM << 11 | (dst) << 8 | (imm8) << 0 )
#define ENCODE_IMM5(op, dst, src1, imm5) ( (op)   << 12 | M_IMM << 11 | (dst) << 8 | (src1) << 5 | (((imm5) << 0) & 0x1F))

#define ENCODE_REG1(op, dst)             ( (op) << 12 | M_REG << 11 | (dst) << 8 )
#define ENCODE_REG2(op, dst, src1)       ( (op) << 12 | M_REG << 11 | (dst) << 8 | (src1) << 5 )
#define ENCODE_REG3(op, dst, src1, src2) ( (op) << 12 | M_REG << 11 | (dst) << 8 | (src1) << 5 | (src2) << 2)

#define ENCODE_XOR(dst, src1, src2)  ( ENCODE_REG3(OP_AND, dst, src1, src2) | 1 ) // 1 = XOR  flag
#define ENCODE_NAND(dst, src1, src2) ( ENCODE_REG3(OP_AND, dst, src1, src2) | 2 ) // 2 = NAND flag
#define ENCODE_NXOR(dst, src1, src2) ( ENCODE_REG3(OP_AND, dst, src1, src2) | 3 ) // 3 = NXOR flag

#define ENCODE_EQL(dst, src1, src2)  ( ENCODE_REG3(OP_NOT, dst, src1, src2) | 1 ) // 1 = EQL  flag
#define ENCODE_NQL(dst, src1, src2)  ( ENCODE_REG3(OP_NOT, dst, src1, src2) | 2 ) // 2 = NQL  flag
#define ENCODE_LTH(dst, src1, src2)  ( ENCODE_REG3(OP_NOT, dst, src1, src2) | 3 ) // 3 = LTH  flag

#define ENCODE_LDP(dst, src1)        ( ENCODE_REG2(OP_LDR, dst, src1)       | 1 ) // 1 = LDP flag
#define ENCODE_LDV(vc, dst, addr)    ( ENCODE_REG3(OP_LDR, vc, dst, addr)   | 2 ) // 2 = LDV flag
#define ENCODE_LDM(dst, src1)        ( ENCODE_REG2(OP_LDR, dst, src1)       | 3 ) // 3 = LDM flag

#define ENCODE_STVP(x, y, color)     ( ENCODE_REG3(OP_STV, x, y, color)     | 1 )
#define ENCODE_SHLR(dst, src1, src2) ( ENCODE_REG3(OP_STV, dst, src1, src2) | 2 ) // 2 = SHLR flag
#define ENCODE_SHRR(dst, src1, src2) ( ENCODE_REG3(OP_STV, dst, src1, src2) | 3 ) // 3 = SHRR flag
#define ENCODE_SHLI(dst, src1, imm4) \
  ( OP_SYS << 12 | M_REG << 11 | ( (dst) << 8 | (src1) << 5 | ((imm4) & 0xF) << 1 | 0 ) ) // 0 = SHLI flag
#define ENCODE_SHRI(dst, src1, imm4) \
  ( OP_SYS << 12 | M_REG << 11 | ( (dst) << 8 | (src1) << 5 | ((imm4) & 0xF) << 1 | 1 ) ) // 1 = SHRI flag

#define ENCODE_BWL(off11)             ( OP_BWL << 12 | M_IMM << 11 | ((off11) & 0x7FF) )
#define ENCODE_RET()                  ( ENCODE_REG1(OP_BWL, LR) )

#define ENCODE_ADDI(dst, src1, imm8) ( ENCODE_IMM5(OP_ALU, dst, src1, imm8) | 0 ) // imm8 0 = ADD flag
#define ENCODE_SUBI(dst, src1, imm3) ( ENCODE_REG3(OP_BWL, dst, src1, ((imm3) - 1) & 0x7) | 1 ) // 1 = SUB flag
#define ENCODE_MULI(dst, src1, imm3) ( ENCODE_REG3(OP_BWL, dst, src1, ((imm3) - 1) & 0x7) | 2 ) // 2 = MUL flag
#define ENCODE_DIVI(dst, src1, imm3) ( ENCODE_REG3(OP_BWL, dst, src1, ((imm3) - 1) & 0x7) | 3 ) // 3 = DIV flag

#define ENCODE_ADDR(dst, src1, src2) ( ENCODE_REG3(OP_ALU, dst, src1, src2) | 0 ) // reg3 0 = ADD flag
#define ENCODE_SUBR(dst, src1, src2) ( ENCODE_REG3(OP_ALU, dst, src1, src2) | 1 ) // 1 = SUB flag
#define ENCODE_MULR(dst, src1, src2) ( ENCODE_REG3(OP_ALU, dst, src1, src2) | 2 ) // 2 = MUL flag
#define ENCODE_DIVR(dst, src1, src2) ( ENCODE_REG3(OP_ALU, dst, src1, src2) | 3 ) // 2 = DIV flag

#define ENCODE_STBL(addr, src)  ( ENCODE_REG2(OP_BIZ, addr, src) | (0 << 4) | 1 )
#define ENCODE_STBH(addr, src)  ( ENCODE_REG2(OP_BIZ, addr, src) | (1 << 4) | 1 )
#define ENCODE_LDBL(dst, addr)  ( ENCODE_REG2(OP_BIZ, dst, addr) | (0 << 4) | 2 )
#define ENCODE_LDBH(dst, addr)  ( ENCODE_REG2(OP_BIZ, dst, addr) | (1 << 4) | 2 )

#define ENCODE_LDVP(dst, X, Y)  ( ENCODE_REG3(OP_LEA, dst, X, Y) | 1 )

#define DECODE_OPCODE(ins)    ((  (ins) >> 12) & 0x0F )
#define DECODE_MODE(ins)      ((  (ins) >> 11) & 0x01 )
#define DECODE_SOP(ins)       ((  (ins) >> 3 ) & 0xFF )
#define DECODE_FLG1(ins)      ((  (ins) >> 0 ) & 0x02 )
#define DECODE_FLG2(ins)      ((  (ins) >> 0 ) & 0x03 )
#define DECODE_IMM8(ins)      ((  (ins) >> 0 ) & 0xFF )
#define DECODE_IMM6(ins)      ((  (ins) >> 0 ) & 0x3F )
#define DECODE_IMM5(ins)      ((  (ins) >> 0 ) & 0x1F )
#define DECODE_IMM4(ins)      ((  (ins) >> 1 ) & 0x0F )
#define DECODE_IMM3(ins)      (( ((ins) >> 2 ) & 0x07 ) + 1)   // imm3 1-8 not 0-7
#define DECODE_DST(ins)       ((  (ins) >> 8 ) & 0x07 )
#define DECODE_SRC1(ins)      ((  (ins) >> 5 ) & 0x07 )
#define DECODE_SRC2(ins)      ((  (ins) >> 2 ) & 0x07 )
#define DECODE_OFF11(ins)     (((((ins) >> 0 ) & 0x7FF) ^ 0x400) - 0x400)
#define DECODE_LH(ins)        (( ((ins) >> 4 ) & 0x01 ) * 8 )

#define LH          DECODE_LH(ins)
#define SOP         DECODE_SOP(ins)
#define FLG1        DECODE_FLG1(ins)
#define FLG2        DECODE_FLG2(ins)
#define OP          DECODE_OPCODE(ins)
#define MODE        DECODE_MODE(ins)
#define IMM8        DECODE_IMM8(ins)
#define IMM5        DECODE_IMM5(ins)
#define IMM4        DECODE_IMM4(ins)
#define IMM3        DECODE_IMM3(ins)
#define DST   (cpu[ DECODE_DST(ins)  ])
#define SRC1  (cpu[ DECODE_SRC1(ins) ])
#define SRC2  (cpu[ DECODE_SRC2(ins) ])
#define OFF11       DECODE_OFF11(ins)

#endif // __GLOBAL_H__
