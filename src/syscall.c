static u8 _SDMP(void)
{
  u16 fmt = avm.cpu[R0];
  u16 chr = avm.cpu[R1];

  switch(fmt) {
    case DNUM: printf("%d", chr);                             break;
    case DHEX: printf("0x%02X", chr);                         break;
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

  if (fmt == DCHR) {
    int c = getchar();
    avm.cpu[R0] = (c == EOF);          // status: 0 ok, 1 EOF
    avm.cpu[R1] = (c == EOF) ? 0 : (u8)c;
    return 0;
  }

  if (fmt != DNUM && fmt != DHEX) {
    LOGE("invalid input format (0x%02X) pc=0x%04X", fmt, avm.pc);
    return ERR_INVALID_DMP_FORMAT;
  }

  char line[32];
  while (fgets(line, sizeof(line), stdin) != NULL) {
    char *end;
    long v = strtol(line, &end, fmt == DHEX ? 16 : 10);
    if (end == line || (*end != '\n' && *end != '\0')) continue;
    if (v < 0 || v > 0xFFFF) continue;

    avm.cpu[R0] = 0;
    avm.cpu[R1] = (u16)v;
    return 0;
  }

  avm.cpu[R0] = 1;                     // EOF
  avm.cpu[R1] = 0;
  return 0;
}

static u8 _SLDR(void)
{

  u16 rc   = avm.cpu[R0];
  u16 addr = avm.cpu[R1];

  avm.rc = rc;
  avm.pc = addr;

  return 0;
}

static u8 (*_SYS[])(void) = {
  [SDMP] = _SDMP, [SBRK] = _SBRK, /* SEXT */ [SINT] = _SINT,
  [SLDR] = _SLDR,
};
