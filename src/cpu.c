#include <Logging.h>

// Every set of instruction is 16 bit
//
// ADD/SUB/MUL /DIV reg = [ OP : 4 ][ M_REG : 1 ][ DST : 3 ][ SRC1 : 3 ][ SRC2 : 3 ][ FLAG : 2 ]
// AND/XOR/NAND/NOR reg = [ OP : 4 ][ M_REG : 1 ][ DST : 3 ][ SRC1 : 3 ][ SRC2 : 3 ][ FLAG : 2 ]
// NOT/EQL/NQL /LTH reg = [ OP : 4 ][ M_REG : 1 ][ DST : 3 ][ SRC1 : 3 ][ FLAG : 2 ][ PADD : 3 ]
//
// SYS reg     = [ OP : 4 ][ M_REG : 1 ][ SOP  : 3 ][        PADD : 8        ]
//
// BWL reg     = [ OP : 4 ][ M_REG : 1 ][ BASE : 3 ][        PADD : 8        ]
// MOV reg     = [ OP : 4 ][ M_REG : 1 ][ DST  : 3 ][ SRC1 : 3 ][  PADD : 5  ]
// BNZ reg     = [ OP : 4 ][ M_REG : 1 ][ COND : 3 ][ SRC1 : 3 ][  PADD : 5  ]
// LEA reg     = [ OP : 4 ][ M_REG : 1 ][ DST  : 3 ][ SRC1 : 3 ][  PADD : 5  ]
// LDR reg     = [ OP : 4 ][ M_REG : 1 ][ DST  : 3 ][ SRC1 : 3 ][  PADD : 5  ]
// STR reg     = [ OP : 4 ][ M_REG : 1 ][ DST  : 3 ][ SRC1 : 3 ][  PADD : 5  ]
// BIZ reg     = [ OP : 4 ][ M_REG : 1 ][ DST  : 3 ][        PADD : 8        ]
//
// BWL off11   = [ OP : 4 ][ M_IMM : 1 ][            off11 : 11              ]
// MOV imm8    = [ OP : 4 ][ M_IMM : 1 ][ DST  : 3 ][        imm8 : 8        ]
// NOT imm8    = [ OP : 4 ][ M_IMM : 1 ][ DST  : 3 ][        imm8 : 8        ]
// BNZ imm8    = [ OP : 4 ][ M_IMM : 1 ][ COND : 3 ][        imm8 : 8        ]
// ADD imm5    = [ OP : 4 ][ M_IMM : 1 ][ DST  : 3 ][ SRC1 : 3 ][  imm5 : 5  ]
// AND imm5    = [ OP : 4 ][ M_IMM : 1 ][ DST  : 3 ][ SRC1 : 3 ][  imm5 : 5  ]
// SYS sop     = [ OP : 4 ][ M_IMM : 1 ][        sop : 8       ][  PADD : 3  ]
//
// LEA imm8    = [ OP : 4 ][ M_IMM : 1 ][ DST : 3 ][         imm8 : 8        ]
// LDR imm5    = [ OP : 4 ][ M_IMM : 1 ][ DST : 3 ][ SRC1 : 3 ][   imm5 : 5  ]
// STR imm8    = [ OP : 4 ][ M_IMM : 1 ][ DST : 3 ][         imm8 : 8        ]
// BIZ imm8    = [ OP : 4 ][ M_IMM : 1 ][ COND : 3 ][        imm8 : 8        ]
//
// example:
//   BIN: 0001  0       000   01000011
//   ASM: MOV   M_IMM   R0    67
//   HEX: 0x1043
//
//   BIN: 0010  1     010  001  000  00
//   ASM: ADD   M_REG R2   R1   R0   PAD
//   HEX: 0x2A20

#include "display.c"
#include "global.h"

static u8 sdmp(u16 pc)
{
  u16 arg0 = cpu[R0];
  u16 arg1 = cpu[R1];
  switch(arg0) {
    case DNUM: printf("%d", arg1);                        break;
    case DHEX: printf("0x%02X", arg1);                    break;
    case DCHR: printf("%.*s",  (int)sizeof(arg1), (u8*)&arg1); break;
    default: {
      LOGE("invalid DMP format (0x%02X) pc=0x%04X", arg0, pc);
      return ERR_INVALID_DMP_FORMAT;
    }
  }

  return 0;
}

static u8 run_rom(u16 *rom, u16 rom_size)
{

  if (rom_size > MAX_ROM_SIZE) {
    LOGE("your rom is to large (%hu) MAX_ROM_SIZE = %d", rom_size, MAX_ROM_SIZE);
    return ERR_ROM_TO_LARGE;
  }

  memcpy(&mem[START_ROM], rom, rom_size * sizeof(rom[0]));

  u32 counter = 0;
  for(u16 pc = START_ROM; pc < START_ROM + rom_size; ++pc) {
    u16 ins = mem[pc];

    switch(OP) {
      case OP_BWL: {
        u16 next = pc + 1;
        u16 addr = (MODE == M_REG) ? DST : next + OFF11;
        cpu[LR]  = next;
        pc       = addr - 1;
      } break;

      case OP_MOV: { DST = (MODE == M_IMM) ? IMM8 : SRC1; } break;

      case OP_ADD: {
        if(MODE == M_IMM) { DST = SRC1 + IMM5; }
        else              {
          switch(FLAG) {
            case 0: DST =      SRC1 + SRC2; break;
            case 1: DST =      SRC1 - SRC2; break;
            case 2: DST = (u32)SRC1 * SRC2; break;
            // MOTE: iam not sure it would be better if just silent or crash
            case 3: DST = SRC2 != 0 ? SRC1 / SRC2 : 0; break;
            default: LOGE("invalid SUB flag (%d) pc=0x%04X", FLAG, pc); return ERR_INVALID_SUB_FLAG;
          }
        }
      } break;

      case OP_AND: {
        if(MODE == M_IMM) { DST = SRC1 & IMM5; }
        else              {
          switch(FLAG) {
            case 0: DST =   SRC1 & SRC2;  break;
            case 1: DST =   SRC1 ^ SRC2;  break;
            case 2: DST = ~(SRC1 & SRC2); break;
            case 3: DST = ~(SRC1 ^ SRC2); break;
            default: LOGE("invalid AND flag (%d) pc=0x%04X", FLAG, pc); return ERR_INVALID_AND_FLAG;
          }
        }
      } break;

      case OP_NOT: {
        if(MODE == M_IMM) { DST = ~IMM8; }
        else              {
          switch(FLAG) {
            case 0: DST =  ~SRC1;         break;
            case 1: DST =   SRC1 == SRC2; break;
            case 2: DST =   SRC1 != SRC2; break;
            case 3: DST =   SRC1 <  SRC2; break;
            default: LOGE("invalid NOT flag (%d) pc=0x%04X", FLAG, pc); return ERR_INVALID_NOT_FLAG;
          }
        }

      } break;

      case OP_BNZ: { if(DST != 0) pc -=  ((MODE == M_IMM) ? IMM8 : SRC1);      } break;
      case OP_BIZ: { if(DST == 0) pc +=  ((MODE == M_IMM) ? IMM8 : SRC1);      } break;

      case OP_LDR: { DST      =          ((MODE == M_IMM) ? IMM5 : mem[SRC1]); } break;
      case OP_LEA: { DST      = pc + 1 + ((MODE == M_IMM) ? IMM8 : SRC1);      } break;
      case OP_STR: { mem[DST] =          ((MODE == M_IMM) ? IMM8 : SRC1);      } break;
      case OP_SYS: {
        u8 sop = IMM8; // size of sop same as imm8
        switch(sop) {
          case SDMP: if(sdmp(pc) != 0) return 1; break;
          case SEXT: return cpu[R0];

          default: {
            LOGE("invalid SysOpcode (0x%02X) pc=0x%04X", sop, pc);
            return ERR_INVALID_SYS_OPCODE;
          }
        }
      } break;

      default: LOGE("invalid Opcode (0x%02X) pc=0x%04X", OP, pc); return ERR_INVALID_OPCODE;
    }

    if(++counter >= INS_PER_FRAME) {
      display();
      counter = 0;
    }
  }

  return ERR_OK;
}
