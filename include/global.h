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

#define MAX_REGISTER 8

#define MAX_MEMORY        65536  // 128 KiB
#define MAX_ROM_SIZE      4096   // 8 KiB
#define START_ROM         (MAX_MEMORY - MAX_ROM_SIZE - 0x000000)
#define SCREEN_W          (80) // 160
#define SCREEN_H          (48) // 144
#define MAX_VRAM          (SCREEN_W * SCREEN_H)
#define VRAM_START        (MAX_MEMORY - MAX_ROM_SIZE - MAX_VRAM)
#define VRAM_END          (MAX_MEMORY - MAX_ROM_SIZE - 0x000000)
#define INS_PER_FRAME     100000
#define TARGET_FPS        60

static u16 cpu[MAX_REGISTER] = { 0 };
static u16 ram[MAX_MEMORY  ] = { 0 };
static u16 rom[MAX_ROM_SIZE] = { 0 };
static u16 pc                = 0x0000;

static_assert(MAX_MEMORY - 1 <= UINT16_MAX, "MEMORY bigger than 16 bit max");

typedef enum {
  OP_BWL = 0x0,
  OP_MOV = 0x1,
  OP_ADD = 0x2,
  OP_NOT = 0x3,
  OP_AND = 0x4,
  OP_BNZ = 0x5,
  OP_STR = 0x6,
  OP_LEA = 0x7,
  OP_LDR = 0x8,
  OP_BIZ = 0x9,
  // We still have 5 opcode again
  OP_SYS = 0xf,
} Opcode;

typedef enum {
  ERR_OK = 0,
  ERR_UNEXPECTED_ERROR,
  ERR_INVALID_OPCODE,
  ERR_INVALID_DMP_FORMAT,
  ERR_INVALID_SYS_OPCODE,
  ERR_INVALID_MODE,
  ERR_INVALID_SUB_FLAG,
  ERR_INVALID_AND_FLAG,
  ERR_INVALID_NOT_FLAG,
  ERR_INVALID_MEMORY_ADDRESS,
  ERR_ROM_TO_LARGE,
} Error;

typedef enum {
  SDMP, SBRK, SEXT,
} SysOpcode;

typedef enum {
  DNUM, DCHR, DHEX,
} DMPFormat;

typedef enum {
  R0, R1, R2, R3, R4, R5, R6, R7,
} Register;

#define LR R7

typedef enum {
  M_IMM, M_REG,
} Mode;

#define ENCODE_IM8(op, dst, imm8)       \
  (                                     \
    (op)     << 12 |                    \
    M_IMM    << 11 |                    \
    (dst)    << 8  |                    \
    (imm8)   << 0                       \
  )

#define ENCODE_IM5(op, dst, src1, imm5) \
  (                                     \
    (op)     << 12 |                    \
    M_IMM    << 11 |                    \
    (dst)    << 8  |                    \
    (src1)   << 5  |                    \
    (((imm5) << 0) & 0x1F)              \
  )

#define ENCODE_RE1(op, dst)             \
  (                                     \
    (op)     << 12 |                    \
    M_REG    << 11 |                    \
    (dst)    << 8                       \
  )

#define ENCODE_RE2(op, dst, src1)       \
  (                                     \
    (op)     << 12 |                    \
    M_REG    << 11 |                    \
    (dst)    << 8  |                    \
    (src1)   << 5                       \
  )

#define ENCODE_RE3(op, dst, src1, src2) \
  (                                     \
    (op)     << 12 |                    \
    M_REG    << 11 |                    \
    (dst)    << 8  |                    \
    (src1)   << 5  |                    \
    (src2)   << 2                       \
  )

#define ENCODE_SUB(dst, src1, src2)  ( ENCODE_RE3(OP_ADD, dst, src1, src2) | 1 ) // 1 = SUB flag
#define ENCODE_MUL(dst, src1, src2)  ( ENCODE_RE3(OP_ADD, dst, src1, src2) | 2 ) // 2 = MUL flag
#define ENCODE_DIV(dst, src1, src2)  ( ENCODE_RE3(OP_ADD, dst, src1, src2) | 3 ) // 2 = DIV flag

#define ENCODE_XOR(dst, src1, src2)  ( ENCODE_RE3(OP_AND, dst, src1, src2) | 1 ) // 1 = XOR  flag
#define ENCODE_NAND(dst, src1, src2) ( ENCODE_RE3(OP_AND, dst, src1, src2) | 2 ) // 2 = NAND flag
#define ENCODE_NXOR(dst, src1, src2) ( ENCODE_RE3(OP_AND, dst, src1, src2) | 3 ) // 3 = NXOR flag

#define ENCODE_EQL(dst, src1, src2)  ( ENCODE_RE3(OP_NOT, dst, src1, src2) | 1 ) // 1 = EQL  flag
#define ENCODE_NQL(dst, src1, src2)  ( ENCODE_RE3(OP_NOT, dst, src1, src2) | 2 ) // 2 = NQL  flag
#define ENCODE_LTH(dst, src1, src2)  ( ENCODE_RE3(OP_NOT, dst, src1, src2) | 3 ) // 3 = LTH  flag

#define ENCODE_SYS(sop)             ( OP_SYS << 12 | ((sop) & 0xFF) )
#define ENCODE_BWL(off11)           ( OP_BWL << 12 | M_IMM << 11 | ((off11) & 0x7FF) )

#define ENCODE_RET() ENCODE_RE1(OP_BWL, LR)

#define RGB565(r, g, b) ((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3))

#define FLG2        ((  (ins) >> 0 ) & 0x03 )
#define OP          ((  (ins) >> 12) & 0x0F )
#define MODE        ((  (ins) >> 11) & 0x01 )
#define IMM8        ((  (ins) >> 0 ) & 0xFF )
#define IMM5        ((  (ins) >> 0 ) & 0x1F )
#define DST   (cpu[ ((  (ins) >> 8 ) & 0x07 ) ])
#define SRC1  (cpu[ ((  (ins) >> 5 ) & 0x07 ) ])
#define SRC2  (cpu[ ((  (ins) >> 2 ) & 0x07 ) ])
#define OFF11       (((((ins) >> 0 ) & 0x7FF) ^ 0x400) - 0x400)

#endif // __GLOBAL_H__
