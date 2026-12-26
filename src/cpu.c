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
// ADDr reg   = [OP:4=0x2][M_REG:1=1][DST:3][SRC1:3][SRC2:3][FLG2:2=0]
// SUBr reg   = [OP:4=0x2][M_REG:1=1][DST:3][SRC1:3][SRC2:3][FLG2:2=1]
// MULr reg   = [OP:4=0x2][M_REG:1=1][DST:3][SRC1:3][SRC2:3][FLG2:2=2]
// DIVr reg   = [OP:4=0x2][M_REG:1=1][DST:3][SRC1:3][SRC2:3][FLG2:2=3]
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
// LDV  reg   = [OP:4=0x8][M_REG:1=1][VC :3][SRC1:3][SRC2:3][FLG2:2=2]
// LDM  reg   = [OP:4=0x8][M_REG:1=1][DST:3][SRC1:3][PAD :3][FLG2:2=3]
// BIZ  reg   = [OP:4=0x9][M_REG:1=1][DST:3][         PAD:8          ]
//
// STV  reg   = [OP:4=0xA][M_REG:1=1][VC :3][SRC1:3][SRC2:3][FLG2:2=0]
// STVP reg   = [OP:4=0xA][M_REG:1=1][X  :3][CLR :3][Y   :3][FLG2:2=1]
// SHFL reg   = [OP:4=0xA][M_REG:1=1][DST:3][SRC1:3][SRC2:3][FLG2:2=2]
// SHFR reg   = [OP:4=0xA][M_REG:1=1][DST:3][SRC1:3][SRC2:3][FLG2:2=3]
//
// STM  reg   = [OP:4=0xB][M_REG:1=1][DST:3][SRC1:3][      PAD:5     ]
// SYS  reg   = [OP:4=0xF][M_REG:1=1][SSR:3][        PAD :8          ]  // SSR = SYS mumber register
//
// -------------------------- IMM MODE -------------------------------
// BWL  off11 = [OP:4=0x0][M_IMM:1=0][          off11:11             ]
// MOV  imm8  = [OP:4=0x1][M_IMM:1=0][DST:3][        imm8:8          ]
// ADDi imm5  = [OP:4=0x2][M_IMM:1=0][DST:3][SRC1:3][     imm5:5     ]
// NOT  imm8  = [OP:4=0x3][M_IMM:1=0][DST:3][        imm8:8          ]
// AND  imm5  = [OP:4=0x4][M_IMM:1=0][DST:3][SRC1:3][     imm5:5     ]
// BNZ  imm8  = [OP:4=0x5][M_IMM:1=0][CND:3][        imm8:8          ]
// STR  imm8  = [OP:4=0x6][M_IMM:1=0][DST:3][        imm8:8          ]
// LEA  imm8  = [OP:4=0x7][M_IMM:1=0][DST:3][        imm8:8          ]
// LDR  imm5  = [OP:4=0x8][M_IMM:1=0][DST:3][SRC1:3][     imm5:5     ]
// BIZ  imm8  = [OP:4=0x9][M_IMM:1=0][CND:3][        imm8:8          ]
// STV  imm5  = [OP:4=0xA][M_IMM:1=0][DST:3][VC  :3][     imm5:5     ]
// STM  imm8  = [OP:4=0xB][M_IMM:1=0][DST:3][        imm8:8          ]
//
// SYS  imm8  = [OP:4=0xf][M_IMM:1=0][PAD:3][        imm8:8          ]
// SHFL imm4  = [OP:4=0xf][M_REG:1=1][DST:3][SRC1:3][  imm4:4 ][DiR:1=0]
// SHFR imm4  = [OP:4=0xf][M_REG:1=1][DST:3][SRC1:3][  imm4:4 ][DiR:1=1]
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

  for (u8 b = 0; b < rom_count; b++) {
    if(rom_size[b] >= MAX_ROM_SIZE - 1) {
      LOGE("your rom is too large (%hu)", rom_size[b]);
      return ERR_ROM_TO_LARGE;
    }
    memcpy(avm.rom[b], rom_data[b], rom_size[b] * sizeof(u16));
  }

  static bool frame_done = false;
  u16 *vram = &avm.vram[0][0];
  u16 *mram = avm.mram;
  u16 *cpu  = avm.cpu;

  u32 counter = 0;

  for(*pc = START_ROM; *pc < rom_size[*rc]; ++(*pc)) {
    u16 *ram  = avm.ram[*rc];
    u16 *rom  = avm.rom[*rc];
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

      case OP_ALU: {
        if(MODE == M_IMM) { DST = SRC1 + IMM5; }
        else              {
          switch(FLG2) {
            case 0: DST =      SRC1 + SRC2; break;
            case 1: DST =      SRC1 - SRC2; break;
            case 2: DST = (u32)SRC1 * SRC2; break;
            // NOTE: iam not sure it would be better if just silent or crash
            case 3: DST = SRC2 ? SRC1 / SRC2 : 0; break;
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
            case 0: if(SRC1 >= MAX_RAM_SIZE ) goto invalid_read_mem;
                    else                      DST = ram[SRC1];  break;
            case 1: if(SRC1 >= MAX_ROM_SIZE ) goto invalid_read_mem;
                    else                      DST = rom[SRC1];  break;
            case 3: if(SRC1 >= MAX_MRAM_SIZE) goto invalid_read_mem;
                    else                      DST = mram[SRC1]; break;

            case 2: {
              u16 vc = DST;
              u32 i  = (u32)vc * MAX_VRAM_SIZE + SRC2;
              if(vc >= MAX_VRAM_COUNT || i >= (u32)MAX_VRAM_COUNT * MAX_VRAM_SIZE)
                goto invalid_read_mem;
              cpu[DECODE_SRC1(ins)] = vram[i];
            } break;


            default: LOGE("invalid NOT flag (%d) pc=0x%04X", FLG2, *pc); return ERR_INVALID_LDR_FLAG;
            }
          }
        } break;

      case OP_STR: {
        if(DST >= MAX_ROM_SIZE) goto invalid_write_mem;
        else                    ram[DST] = ((MODE == M_IMM) ? IMM8 : SRC1);
      } break;

      case OP_STM: {
        if(DST >= MAX_MRAM_SIZE) goto invalid_write_mem;
        else                     mram[DST] = ((MODE == M_IMM) ? IMM8 : SRC1);
      } break;

      case OP_STV: {
        if(MODE == M_REG && (FLG2 & 2)) {           // 2 = SHFL, 3 = SHFR
          u16 n = SRC2;
          if(n > 15)        DST = 0;
          else if (ins & 1) DST = SRC1 >> n;
          else              DST = SRC1 << n;
          break;                                     // leaves switch(OP)
        }

        u32 i;                                       // index into whole screen
        u16 color;

        if(MODE == M_REG && FLG2 == 1) {            // STVP: X, CLR, Y
          if(DST >= SCREEN_W || SRC2 >= SCREEN_H) goto invalid_write_mem;
          i     = (u32)SRC2 * SCREEN_W + DST;
          color = SRC1;
        } else {                                     // STV
          u16 vc   = (MODE == M_IMM) ? SRC1 : DST;
          u16 addr = (MODE == M_IMM) ? DST  : SRC1;

          i     = (u32)vc * MAX_VRAM_SIZE + addr;    // addr may cross into next bank
          color = (MODE == M_IMM) ? IMM5 : SRC2;

          if(i == MAX_VRAM_SIZE) frame_done = true;

          if(vc >= MAX_VRAM_COUNT || i >= (u32)MAX_VRAM_COUNT * MAX_VRAM_SIZE)
            goto invalid_write_mem;
        }
        vram[i] = color;
        break;

      }

      case OP_SYS: {
        u8 SYSNUM = -1;
        if      (MODE == M_IMM) { SYSNUM = SOP;                 }
        else if((ins & 1) == 1) { DST    = SRC1 >> IMM4; break; }
        else if((ins & 1) == 0) { DST    = SRC1 << IMM4; break; }
        else                    { SYSNUM = DST;                 }

        if(SYSNUM == SEXT) return cpu[R0];

        if(SYSNUM >= ARRLEN(_SYS) || _SYS[SYSNUM] == NULL) {
          LOGE("invalid SYS number (0x%02X) pc=0x%04X", SOP, *pc);
          return ERR_INVALID_SYS_NUMBER;
        }

        u8 err = _SYS[SYSNUM]();
        if(err != ERR_OK) return err;
      } break;

      default: LOGE("invalid Opcode (0x%02X) pc=0x%04X", OP, *pc); return ERR_INVALID_OPCODE;
    }

    if( is_gui ) {
      if(++counter >= INS_PER_FRAME || frame_done) {
        display();
        counter    = 0;
        frame_done = false;
      }
    }
  }

  if( is_gui ) {
    while( true ) {
      if(++counter >= INS_PER_FRAME || frame_done) {
        display();
        counter = 0;
        frame_done = false;
      }
    }
  }

  return ERR_OK;

invalid_write_mem:
    LOGE("invalid write memori pc=0x%04X", *pc);
    return ERR_INVALID_MEMORY_ADDRESS;

invalid_read_mem:
    LOGE("invalid read memori pc=0x%04X", *pc);
    return ERR_INVALID_MEMORY_ADDRESS;
}
