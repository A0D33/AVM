#include <raylib.h>

#define STREAM_SAMPLE_BUFFER 4096
#define SAMPLE_RATE          44100
#define BIT_RATE             16
#define CHANNELS             1

static AudioStream stream = { 0 };

static void speaker_close(void)
{
  UnloadAudioStream(stream);
  CloseAudioDevice();
}

static void speaker_open(void)
{
  InitAudioDevice();
  SetAudioStreamBufferSizeDefault(STREAM_SAMPLE_BUFFER);
  stream = LoadAudioStream(SAMPLE_RATE, BIT_RATE, CHANNELS);
  PlayAudioStream(stream);

  atexit(speaker_close);
}

static void play(void)
{
  if (!IsAudioDeviceReady()) speaker_open();

  if (IsAudioStreamProcessed(stream)) {
    UpdateAudioStream(stream, avm.mram, STREAM_SAMPLE_BUFFER);
  }
}
