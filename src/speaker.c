#include <stdatomic.h>
#include <raylib.h>

#define STREAM_SAMPLE_BUFFER 2048
#define SAMPLE_RATE          44100
#define BIT_RATE             16
#define CHANNELS             1

static AudioStream stream = { 0 };
static u16 audio_bits     = BIT_RATE;
static u16 audio_channels = CHANNELS;
static _Atomic u32 spk_r  = 0;
static _Atomic u32 spk_w  = 0;

static void speaker_callback(void *buffer, unsigned int frames)
{
  u32 r     = atomic_load_explicit(&spk_r, memory_order_relaxed);
  u32 w     = atomic_load_explicit(&spk_w, memory_order_acquire);
  u32 avail = (w - r) & (MAX_MRAM_SIZE - 1);

  if(audio_bits == 8) {
    u32 bytes_needed = (u32)frames * audio_channels;
    u8 *dst = (u8 *)buffer;
    u32 bi  = 0;
    while(bi < bytes_needed && avail > 0) {
      u16 word = avm.mram[r];
      r = (r + 1) & (MAX_MRAM_SIZE - 1);
      avail--;
      dst[bi++] = (u8)(word & 0xFF);
      if(bi < bytes_needed) dst[bi++] = (u8)(word >> 8);
    }
    if(bi < bytes_needed) {
      memset(dst + bi, 0x80, bytes_needed - bi);
    }
  } else {
    u32 words_needed = (u32)frames * audio_channels;
    u32 take = avail < words_needed ? avail : words_needed;
    u16 *dst = (u16 *)buffer;
    for(u32 i = 0; i < take; i++) {
      dst[i] = avm.mram[r];
      r = (r + 1) & (MAX_MRAM_SIZE - 1);
    }
    if(take < words_needed) {
      memset(dst + take, 0, (words_needed - take) * sizeof(u16));
    }
  }

  atomic_store_explicit(&spk_r, r, memory_order_release);
}

static void speaker_close(void)
{
  if(IsAudioDeviceReady()) {
    UnloadAudioStream(stream);
    CloseAudioDevice();
    stream = (AudioStream){ 0 };
  }
  atomic_store_explicit(&spk_r, 0, memory_order_relaxed);
  atomic_store_explicit(&spk_w, 0, memory_order_relaxed);
}

static void speaker_open(u16 sample_rate, u16 bit_rate, u16 channels)
{
  if(sample_rate == 0) sample_rate = SAMPLE_RATE;
  if(bit_rate != 8 && bit_rate != 16) bit_rate = BIT_RATE;
  if(channels != 1 && channels != 2) channels = CHANNELS;

  if(IsAudioDeviceReady()) speaker_close();

  audio_bits     = bit_rate;
  audio_channels = channels;
  atomic_store_explicit(&spk_r, 0, memory_order_relaxed);
  atomic_store_explicit(&spk_w, 0, memory_order_relaxed);

  SetTraceLogLevel(LOG_WARNING);
  InitAudioDevice();
  SetAudioStreamBufferSizeDefault(STREAM_SAMPLE_BUFFER);
  stream = LoadAudioStream(sample_rate, bit_rate, channels);
  SetAudioStreamCallback(stream, speaker_callback);
  PlayAudioStream(stream);

  static bool speaker_atexit = false;
  if(!speaker_atexit) {
    atexit(speaker_close);
    speaker_atexit = true;
  }
}

static u16 speaker_write(const u16 *src, u32 words, u32 src_avail)
{
  if(!src || words == 0 || src_avail == 0) return 0;

  u32 r        = atomic_load_explicit(&spk_r, memory_order_acquire);
  u32 w        = atomic_load_explicit(&spk_w, memory_order_relaxed);
  u32 used     = (w - r) & (MAX_MRAM_SIZE - 1);
  u32 free_cap = (MAX_MRAM_SIZE - 1) - used;
  u32 n        = words < src_avail ? words : src_avail;
  if(n > free_cap) n = free_cap;

  for(u32 i = 0; i < n; i++) {
    avm.mram[w] = src[i];
    w = (w + 1) & (MAX_MRAM_SIZE - 1);
  }
  atomic_store_explicit(&spk_w, w, memory_order_release);
  return (u16)n;
}
