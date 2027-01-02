#include "Logging.h"
#include "global.h"
#include <stdint.h>

// ROM set loader for a folder:
//   u8n / u16n  = code, 8/16-bit address, ROM number n (0 = start)
//   d8n / d16n / d32n = data, read with SDRD, concatenated from n = 0

typedef struct {
  u16 *rom_data[MAX_ROM_COUNT];
  u16  rom_size[MAX_ROM_COUNT];
  u8   rom_count;
} RomSet;

static int chip_open(const char *dir, char kind, unsigned n, FILE **out, u32 *max_words)
{
  static const unsigned bits[] = { 8, 16, 32 };
  int found = false;
  *out = NULL;

  for (int i = 0; i < 3; i++) {
    if(kind == 'u' && bits[i] == 32) continue;     // code is 16-bit at most

    char path[PATH_MAX] = { 0 };
    snprintf(path, sizeof(path), "%s/%c%u%u", dir, kind, bits[i], n);
    FILE *fp = fopen(path, "rb");
    if( !fp ) continue;

    if( found ) {
      LOGE("duplicate chip %c%u in %s", kind, n, dir);
      fclose(fp);
      fclose(*out);
      return -1;
    }
    found      = true;
    *out       = fp;
    *max_words = bits[i] == 32 ? UINT32_MAX : (u32)1 << bits[i];
  }
  return found;
}

// append the file contents to *buf
static bool chip_read(FILE *f, u32 max_words, u16 **buf, u32 *words)
{
  fseek(f, 0, SEEK_END);
  long bytes = ftell(f);
  rewind(f);

  if(bytes <= 0 || bytes % 2 || (u32)(bytes / 2) > max_words) {
    LOGE("invalid chip size (%ld bytes)", bytes);
    return false;
  }

  u32 n   = (u32)(bytes / 2);
  u16 *p  = (u16*)realloc(*buf, (size_t)(*words + n) * sizeof(u16));
  if( !p ) return false;
  *buf = p;

  if(fread(p + *words, sizeof(u16), n, f) != n) return false;
  *words += n;
  return true;
}

static bool romset_load(const char *dir, RomSet *set)
{
  FILE *f;
  u32 max;
  *set = (RomSet){ 0 };

  // code chips: u?0, u?1, ...
  for (unsigned n = 0; n < MAX_ROM_COUNT; n++) {
    int r = chip_open(dir, 'u', n, &f, &max);
    if(r < 0) return false;
    if(r == 0) break;

    u16 *buf = NULL;
    u32 words = 0;
    bool ok = chip_read(f, max, &buf, &words) && words < MAX_ROM_SIZE;
    fclose(f);
    if( !ok ) {
      LOGE("failed to load code chip %u", n);
      free(buf);
      return false;
    }
    set->rom_data[n] = buf;
    set->rom_size[n] = (u16)words;
    set->rom_count   = (u8)(n + 1);
  }

  if( set->rom_count == 0 ) {
    LOGE("no start rom (u80/u160) in %s", dir);
    return false;
  }

  // data chips: d?0, d?1, ...
  for (unsigned n = 0; ; n++) {
    int r = chip_open(dir, 'd', n, &f, &max);
    if(r < 0) return false;
    if(r == 0) break;

    bool ok = chip_read(f, max, &avm.data, &avm.words);
    fclose(f);
    if( !ok ) return false;
  }
  return true;
}
