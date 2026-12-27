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

static u8 _STIM(void)
{
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);

  static u64 start = 0;
  u64 ms = (u64)t.tv_sec * 1000 + t.tv_nsec / 1000000;
  if (!start) start = ms;

  u32 up = (u32)(ms - start);
  avm.cpu[R0] = (u16)up;
  avm.cpu[R1] = (u16)(up >> 16);
  return 0;
}

static u8 _SPRT(void)
{
  avm.frame_done = true;
  ++avm.frames;
  fflush(stdout);
  return 0;
}

static u8 _SDRD(void)
{
  u32 addr = ((u32)avm.cpu[R1] << 16) | avm.cpu[R0];
  avm.cpu[R0] = addr < avm_words ? avm_data[addr] : 0;
  return 0;
}

// Blit a run of pixels from the data ROM straight to VRAM (1.5x scale)
// R0:R1 = data address, R2 = pixel position, R3 = pixel count
static u8 _SBLT(void)
{

  u32 addr = ((u32)avm.cpu[R1] << 16) | avm.cpu[R0];
  u32 pos  = avm.cpu[R2];
  u32 n    = avm.cpu[R3];

  // reject runs that leave the video frame or the data ROM
  if(pos + n > 160 * 120 || addr > avm_words || n > avm_words - addr) return ERR_INVALID_MEMORY_ADDRESS;

  u16 *vram = &avm.vram[0][0];

  for(u32 i = 0; i < n; i++, pos++) {
    u32 x = pos % 160, y = pos / 160;
    u16 c = avm_data[addr + i];

    // top-left screen pixel; 70 is the video's top offset
    u16 *p = vram + (70 + y + y / 2) * SCREEN_W + x + x / 2;

    p[0] = c;
    if(x & 1) p[1] = c;          // odd columns are 2 px wide
    if(y & 1) {                  // odd rows are 2 px tall
      p[SCREEN_W] = c;
      if(x & 1) p[SCREEN_W + 1] = c;
    }
  }
  return 0;
}

// R0 = color, R2 = pixel position, R3 = pixel count
static u8 _SFIL(void)
{
  u16 c   = avm.cpu[R0];
  u32 pos = avm.cpu[R2];
  u32 n   = avm.cpu[R3];
  if(pos + n > 160 * 120) return ERR_INVALID_MEMORY_ADDRESS;

  for(; n > 0; --n, ++pos) {
    u32 x = pos % 160, y = pos / 160;
    u16 *p = &avm.vram[0][0] + (70 + y + y / 2) * SCREEN_W + x + x / 2;
    p[0] = c;
    if(x & 1) p[1] = c;
    if(y & 1) {
      p[SCREEN_W] = c;
      if(x & 1) p[SCREEN_W + 1] = c;
    }
  }
  return 0;
}

#define BIND(SYS) [SYS] = _##SYS

static u8 (*_SYS[])(void) = {
  BIND(SDMP), BIND(SBRK),/*BIND(SEXT),*/BIND(SINT), BIND(SLDR),
  BIND(SPRT), BIND(STIM), BIND(SDRD),   BIND(SBLT), BIND(SFIL),
};
