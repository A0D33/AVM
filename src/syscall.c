// TODO: if possible, make these syscalls not depend on endianness

static u8 _SDMP(void)
{
  u16 fmt = avm.cpu[R0];
  u16 chr = avm.cpu[R1];

  switch(fmt) {
    case DNUM: printf("%d", chr); break;
    case DHEX: printf("%X", chr); break;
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
  LOGI("Breakpoint at (pc=0x%04X : rc=%d)", avm.pc, avm.rc);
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

  if(rc >= MAX_ROM_COUNT) {
    LOGE("invalid SLDR target (%d : 0x%04X)", rc, addr);
    return ERR_INVALID_MEMORY_ADDRESS;
  }

  avm.rc = rc;
  avm.pc = addr - 1;   // run_rom does ++pc afterwards
  return 0;
}

static u64 start_ms = 0;

static u8 _STIM(void)
{
  avm.cpu[R0] = (u16)(now_ms() - start_ms);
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
  avm.cpu[R0] = addr < avm.words ? avm.data[addr] : 0;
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
  if(pos + n > 160 * 120 || addr > avm.words || n > avm.words - addr) return ERR_INVALID_MEMORY_ADDRESS;

  u16 *vram = &avm.vram[0][0];

  for(u32 i = 0; i < n; i++, pos++) {
    u32 x = pos % 160, y = pos / 160;
    u16 c = avm.data[addr + i];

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

// R0 = device (DEV_GFX = 0, DEV_AUDIO = 1), R1 = state (1 = open, 0 = close)
static u8 _SDEV(void)
{
  u16 dev  = avm.cpu[R0];
  u16 open = avm.cpu[R1];

  switch(dev) {
    case DEV_GFX: {
      if( open ) {
        monitor_open();
        avm.gfx_open = true;
      } else {
        avm.gfx_open = false;
        monitor_close();
      }
    } break;
    case DEV_AUDIO: {
      if( open ) {
        speaker_open(avm.cpu[R2], avm.cpu[R3], avm.cpu[R4]);
        avm.audio_open = true;
      } else {
        avm.audio_open = false;
        speaker_close();
      }
    } break;
    default: {
      LOGE("invalid device (%d) pc=0x%04X", dev, avm.pc);
      return ERR_INVALID_DEV_NUMBER;
    }
  }

  return 0;
}

// Write PCM words from RAM (R3 == 0) or Data ROM (R3 != 0) into audio stream
// R0:R1 = address (RAM ptr if R3 == 0, Data ROM 32-bit word addr if R3 != 0)
// R2    = word count, R3 = from_data -> returns R0 = words written
static u8 _SABL(void)
{
  u32 words = avm.cpu[R2];
  if (avm.cpu[R3] == 0) {
    u32 addr = avm.cpu[R0];
    u32 safe = addr < MAX_RAM_SIZE ? (MAX_RAM_SIZE - addr) : 0;
    avm.cpu[R0] = speaker_write(&avm.ram[avm.rc][addr], words, safe);
  } else {
    u32 addr = ((u32)avm.cpu[R1] << 16) | avm.cpu[R0];
    u32 safe = addr < avm.words ? (avm.words - addr) : 0;
    avm.cpu[R0] = speaker_write(addr < avm.words ? &avm.data[addr] : NULL, words, safe);
  }
  return 0;
}

#define BIND(SYS) [SYS] = _##SYS

static u8 (*_SYS[])(void) = {
  BIND(SDMP), BIND(SBRK),/*BIND(SEXT),*/BIND(SINT), BIND(SLDR),
  BIND(SPRT), BIND(STIM), BIND(SDRD),   BIND(SBLT), BIND(SFIL),
  BIND(SDEV), BIND(SABL),
};
