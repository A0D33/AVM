#include <Logging.h>

// Every set of instruction is 16 bit
//
// -------------------------- REG MODE -------------------------------
// BWL  reg   = [OP:4=0x0][M_REG:1=1][BSE:3][     PAD:6    ][FLG2:2=0]
// SUB  imm3  = [OP:4=0x0][M_REG:1=1][DST:3][SRC1:3][imm3:3][FLG2:2=1]
// MUL  imm3  = [OP:4=0x0][M_REG:1=1][DST:3][SRC1:3][imm3:3][FLG2:2=2]
// DIV  imm3  = [OP:4=0x0][M_REG:1=1][DST:3][SRC1:3][imm3:3][FLG2:2=3]
//
// MOV  reg   = [OP:4=0x1][M_REG:1=1][DST:3][SRC1:3][      PAD:5     ]
//
// ADD  reg   = [OP:4=0x2][M_REG:1=1][DST:3][SRC1:3][SRC2:3][FLG2:2=0]
// SUB  reg   = [OP:4=0x2][M_REG:1=1][DST:3][SRC1:3][SRC2:3][FLG2:2=1]
// MUL  reg   = [OP:4=0x2][M_REG:1=1][DST:3][SRC1:3][SRC2:3][FLG2:2=2]
// DIV  reg   = [OP:4=0x2][M_REG:1=1][DST:3][SRC1:3][SRC2:3][FLG2:2=3]
//
// NOT  reg   = [OP:4=0x3][M_REG:1=1][DST:3][SRC1:3][PAD :3][FLG2:2=0]
// EQL  reg   = [OP:4=0x3][M_REG:1=1][DST:3][SRC1:3][SRC2:3][FLG2:2=1]
// NQL  reg   = [OP:4=0x3][M_REG:1=1][DST:3][SRC1:3][SRC2:3][FLG2:2=2]
// LTH  reg   = [OP:4=0x3][M_REG:1=1][DST:3][SRC1:3][SRC2:3][FLG2:2=3]
//
// AND  reg   = [OP:4=0x4][M_REG:1=1][DST:3][SRC1:3][SRC2:3][FLG2:2=0]
// XOR  reg   = [OP:4=0x4][M_REG:1=1][DST:3][SRC1:3][SRC2:3][FLG2:2=1]
// NAND reg   = [OP:4=0x4][M_REG:1=1][DST:3][SRC1:3][SRC2:3][FLG2:2=2]
// NXOR reg   = [OP:4=0x4][M_REG:1=1][DST:3][SRC1:3][SRC2:3][FLG2:2=3]
//
// BNZ  reg   = [OP:4=0x5][M_REG:1=1][CND:3][SRC1:3][      PAD:5     ]
// STR  reg   = [OP:4=0x6][M_REG:1=1][DST:3][SRC1:3][      PAD:5     ]
// LEA  reg   = [OP:4=0x7][M_REG:1=1][DST:3][SRC1:3][      PAD:5     ]
// LDR  reg   = [OP:4=0x8][M_REG:1=1][DST:3][SRC1:3][PAD :3][FLG2:2=0]
// LDP  reg   = [OP:4=0x8][M_REG:1=1][DST:3][SRC1:3][PAD :3][FLG2:2=1]
// LDV  reg   = [OP:4=0x8][M_REG:1=1][DST:3][SRC1:3][PAD :3][FLG2:2=2]
// LDM  reg   = [OP:4=0x8][M_REG:1=1][DST:3][SRC1:3][PAD :3][FLG2:2=3]
// BIZ  reg   = [OP:4=0x9][M_REG:1=1][DST:3][         PAD:8          ]
//
// STV  reg   = [OP:4=0xA][M_REG:1=1][DST:3][SRC1:3][PAD :3][FLG1:1=0][XY:0=0]
// STM  reg   = [OP:4=0xA][M_REG:1=1][DST:3][SRC1:3][      PAD:5     ]
// STVP reg   = [OP:4=0xA][M_REG:1=1][X  :3][CLR :3][Y   :3][FLG1:1=0][XY:1=1]
// SHF  reg   = [OP:4=0xA][M_REG:1=1][DST:3][SRC1:3][SRC2:3][FLG1:1=1][DIR:1]
//
// A32  reg   = [OP:4=0xC][M_REG:1][DST:3][SRC1:3][SRC2:3][FLG2:2]
// SYS  reg   = SYS doesn't have reg mode
//
// -------------------------- IMM MODE -------------------------------
// BWL  off11 = [OP:4=0x0][M_IMM:1=0][          off11:11             ]
// MOV  imm8  = [OP:4=0x1][M_IMM:1=0][DST:3][        imm8:8          ]
// ADD  imm5  = [OP:4=0x2][M_IMM:1=0][DST:3][SRC1:3][     imm5:5     ]
// NOT  imm8  = [OP:4=0x3][M_IMM:1=0][DST:3][        imm8:8          ]
// AND  imm5  = [OP:4=0x4][M_IMM:1=0][DST:3][SRC1:3][     imm5:5     ]
// BNZ  imm8  = [OP:4=0x5][M_IMM:1=0][CND:3][        imm8:8          ]
// STR  imm8  = [OP:4=0x6][M_IMM:1=0][DST:3][        imm8:8          ]
//
// LEA  imm8  = [OP:4=0x7][M_IMM:1=0][DST:3][        imm8:8          ]
// LDR  imm5  = [OP:4=0x8][M_IMM:1=0][DST:3][SRC1:3][     imm5:5     ]
// BIZ  imm8  = [OP:4=0x9][M_IMM:1=0][CND:3][        imm8:8          ]
// STV  imm8  = [OP:4=0xA][M_IMM:1=0][DST:3][        imm8:8          ]
//
// maybe we can get rid of MODE for SYS opcode since its always imm
//
// SYS  imm8  = [OP:4=0xf][M_IMM:1=0][PAD:3][         imm8:8          ]
// SHF  imm4  = [OP:4=0xf][M_REG:1=1][DST:3][SRC1:3][  imm4:4  ][DiR:1]
//
// example:
//   BIN: 0001  0       000   01000011
//   ASM: MOV   M_IMM   R0    67
//   HEX: 0x1043
//
//   BIN: 0010  1     010  001  000  00
//   ASM: ADD   M_REG R2   R1   R0   PAD
//   HEX: 0x2A20

#include "global.h"
#include "monitor.c"
#include "syscall.c"

static void dump(const char *dumpPath, const u16 *data, size_t count)
{
  FILE *fp = fopen(dumpPath, "wb");
  if(fp == NULL) return;

  for(size_t i = 0; i < count; i++) {
    fputc(DECODE_LO(data[i]), fp);
    fputc(DECODE_HI(data[i]), fp);
  }

  fclose(fp);
}

static u8 run_rom(u16 **rom_data, u16 *rom_size, u8 rom_count, bool is_gui)
{

  u16 *pc = &avm.pc;
  u8  *rc = &avm.rc;

  for(*rc = 0; *rc < rom_count; (*rc)++) {

    u16 rsize = rom_size[*rc];
    if (rsize >= MAX_ROM_SIZE - 1) {
      LOGE("your rom is too large (%hu) MAX_ROM_SIZE = %d", rsize, MAX_ROM_SIZE);
      return ERR_ROM_TO_LARGE;
    }

    for(u16 i = 0; i < rsize; i++) {
      avm.rom[*rc][i] = rom_data[*rc][i];
    }

    u16 *ram  = avm.ram[*rc];
    u16 *rom  = avm.rom[*rc];
    u16 *vram = avm.vram;
    u16 *mram = avm.mram;
    u16 *cpu  = avm.cpu;

    u32 counter = 0;
    for(*pc = START_ROM; *pc < rom_size[*rc]; ++(*pc)) {
      u16 ins = rom[*pc];

      switch(OP) {
        case OP_BWL: {

          u16 next = avm.pc + 1;
          u16 addr = (MODE == M_IMM) ? next + OFF11 : DST;

          if( MODE == M_REG) {
            switch(FLG2) {
              case 0: {
                // only write LR if not it self
                if(DECODE_DST(ins) != LR) cpu[LR] = next;
                *pc      = addr - 1;
              } break;
              case 1: DST = SRC1 - IMM3; break;
              case 2: DST = SRC1 * IMM3; break;
              case 3: DST = SRC1 / IMM3; break;
              default: LOGE("invalid BWL flag (%d) pc=0x%04X", FLG2, *pc); return ERR_INVALID_BWL_FLAG;
            }
          } else {
            cpu[LR]  = next;
            *pc      = addr - 1;
          }
        } break;

        case OP_MOV: { DST = (MODE == M_IMM) ? IMM8 : SRC1; } break;

        case OP_ADD: {
          if(MODE == M_IMM) { DST = SRC1 + IMM5; }
          else              {
            switch(FLG2) {
              case 0: DST =      SRC1 + SRC2; break;
              case 1: DST =      SRC1 - SRC2; break;
              case 2: DST = (u32)SRC1 * SRC2; break;
              // NOTE: iam not sure it would be better if just silent or crash
              case 3: DST = SRC2 != 0 ? SRC1 / SRC2 : 0; break;
              default: LOGE("invalid ADD flag (%d) pc=0x%04X", FLG2, *pc); return ERR_INVALID_ADD_FLAG;
            }
          }
        } break;

        case OP_AND: {
          if(MODE == M_IMM) { DST = SRC1 & IMM5; }
          else              {
            switch(FLG2) {
              case 0: DST =   SRC1 & SRC2;  break;
              case 1: DST =   SRC1 ^ SRC2;  break;
              case 2: DST = ~(SRC1 & SRC2); break;
              case 3: DST = ~(SRC1 ^ SRC2); break;
              default: LOGE("invalid AND flag (%d) pc=0x%04X", FLG2, *pc); return ERR_INVALID_AND_FLAG;
            }
          }
        } break;

        case OP_NOT: {
          if(MODE == M_IMM) { DST = ~IMM8; }
          else              {
            switch(FLG2) {
              case 0: DST =  ~SRC1;         break;
              case 1: DST =   SRC1 == SRC2; break;
              case 2: DST =   SRC1 != SRC2; break;
              case 3: DST =   SRC1 <  SRC2; break;
              default: LOGE("invalid NOT flag (%d) pc=0x%04X", FLG2, *pc); return ERR_INVALID_NOT_FLAG;
            }
          }

        } break;

        case OP_BNZ: { if(DST != 0) *pc -=    ((MODE == M_IMM) ? IMM8 : SRC1); } break;
        case OP_BIZ: { if(DST == 0) *pc +=    ((MODE == M_IMM) ? IMM8 : SRC1); } break;
        case OP_LEA: {    DST     = *pc + 1 + ((MODE == M_IMM) ? IMM8 : SRC1); } break;
        case OP_LDR: {
          if(MODE == M_IMM) { DST = ram[IMM5]; }
          else              {
            switch(FLG2) {
              case 0: DST = ram [SRC1]; break;
              case 1: DST = rom [SRC1]; break;
              case 2: DST = vram[SRC1]; break;
              case 3: DST = mram[SRC1]; break;
              default: LOGE("invalid NOT flag (%d) pc=0x%04X", FLG2, *pc); return ERR_INVALID_LDR_FLAG;
              }
            }
          } break;

        case OP_STR: {
          ram[DST] = ((MODE == M_IMM) ? IMM8 : SRC1);
        } break;

        case OP_STM: {
          mram[DST] = ((MODE == M_IMM) ? IMM8 : SRC1);
        } break;

        case OP_STV: {

          u32 addr = 0;

          if      (MODE == M_REG && FLG1) {            // FLG1 = 1: shift
            if      (SRC2 > 15) DST = 0;
            else if (ins  & 1 ) DST = SRC1 >> SRC2;
            else                DST = SRC1 << SRC2;
            break;
          }

          else if (MODE == M_REG && ( ins & 1 ))
            addr = (u32)SRC2 * SCREEN_W + DST; // DST = X, SRC1 = Y
          else
            addr = DST;

          if(addr >= MAX_VRAM) {
            LOGE("invalid write addr (0x%04X) vram pc=0x%04X", DST, *pc);
            return ERR_INVALID_VRAM_ADDRESS;
          }

          vram[addr] = (MODE == M_IMM) ? IMM8 : SRC1;

        } break;

        case OP_A32: {
          u8 d = DECODE_DST(ins)  & 6;       // force even register
          u8 a = DECODE_SRC1(ins) & 6;
          u8 b = DECODE_SRC2(ins) & 6;

          u32 x = cpu[a] | (u32)cpu[a + 1] << 16;
          u32 y = cpu[b] | (u32)cpu[b + 1] << 16;
          u32 r = 0;

          switch (FLG2) {
            case 0: r = x + y;         break;
            case 1: r = x - y;         break;
            case 2: r = x * y;         break;
            case 3: r = y ? x / y : 0; break;
          }

          cpu[d]     = r & 0xFFFF;           // low word
          cpu[d + 1] = r >> 16;              // high word
        } break;

        case OP_SYS: {
          if (MODE == M_IMM) {
            if (SOP == SEXT) return cpu[R0];
            if (SOP >= ARRLEN(_SYS) || _SYS[SOP] == NULL) {
              LOGE("invalid SYS number (0x%02X) pc=0x%04X", SOP, *pc);
              return ERR_INVALID_SYS_NUMBER;
            }
            u8 ok = _SYS[SOP]();
            if (ok != ERR_OK) return ok;
          }
          else if (ins & 1) DST = SRC1 >> IMM4;
          else              DST = SRC1 << IMM4;
        } break;

        default: LOGE("invalid Opcode (0x%02X) pc=0x%04X", OP, *pc); return ERR_INVALID_OPCODE;
      }

      if( is_gui ) {
        if(++counter >= INS_PER_FRAME) {
          display();
          counter = 0;
        }
      }
    }

    if( is_gui ) {
      while( true ) {
        if(++counter >= INS_PER_FRAME) { display(); counter = 0; }
      }
    }

  }

  return ERR_OK;
}
