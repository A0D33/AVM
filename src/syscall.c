static u8 _SDMP(void)
{
  u16 fmt = avm.cpu[R0];
  u16 chr = avm.cpu[R1];

  switch(fmt) {
    case DNUM: printf("%d", chr);     break;
    case DHEX: printf("0x%02X", chr); break;
    case DCHR: {
      char c[2] = { DECODE_LO(chr), DECODE_HI(chr) };
      printf("%.*s", 2, c);
    } break;
    default: {
      LOGE("invalid DMP format (0x%02X) pc=0x%04X", fmt, avm.pc);
      return ERR_INVALID_DMP_FORMAT;
    }
  }

  return 0;
}

static u8 _SBRK(void)
{
  LOGI("Breakpoint at (0x%04X : %d)", avm.pc, avm.rc);
  return ERR_BREAKPOINT;
}

static u8 _SINT(void)
{
  u16 fmt = avm.cpu[R0];
  fflush(stdout);

  if(fmt == DCHR) {
    int c = getchar();
    avm.cpu[R0] = (c == EOF);          // status: 0 ok, 1 EOF
    avm.cpu[R1] = (c == EOF) ? 0 : (u8)c;
    return 0;
  }

  if(fmt != DNUM && fmt != DHEX) {
    LOGE("invalid input format (0x%02X) pc=0x%04X", fmt, avm.pc);
    return ERR_INVALID_DMP_FORMAT;
  }

  char line[32];
  u16 status = 1, value = 0;          // default: EOF

  if(fgets(line, sizeof(line), stdin) != NULL) {
    char *end;
    long v = strtol(line, &end, fmt == DHEX ? 16 : 10);
    bool ok = end != line && (*end == '\n' || *end == '\0')
              && v >= 0 && v <= 0xFFFF;

    status = ok ? 0 : 2;              // 2: invalid input
    value  = ok ? (u16)v : 0;
  }

  avm.cpu[R0] = status;
  avm.cpu[R1] = value;
  return 0;
}

static u8 _SLDR(void)
{
  u16 rc   = avm.cpu[R0];
  u16 addr = avm.cpu[R1];

  if(rc >= MAX_ROM_COUNT || addr >= MAX_ROM_SIZE - 1) {
    LOGE("invalid SLDR target (%d : 0x%04X)", rc, addr);
    return ERR_INVALID_MEMORY_ADDRESS;
  }

  avm.rc = rc;
  avm.pc = addr - 1;   // run_rom does ++pc afterwards
  return 0;
}

static u8 _SPRT(void)
{
  avm.frame_done = true;
  ++avm.frames;
  return 0;
}

#define BIND(SYS) [SYS] = _##SYS

static u8 (*_SYS[])(void) = {
  BIND(SDMP), BIND(SBRK),/*BIND(SEXT),*/BIND(SINT), BIND(SLDR),
  BIND(SPRT),
};
