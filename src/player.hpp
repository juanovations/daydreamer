#pragma once

#include "loop.hpp"

#include <ableton/Link.hpp>
#include <ableton/link/HostTimeFilter.hpp>
#include <miniaudio.h>

#include <chrono>
#include <cstdio>
#include <string>

namespace daydreamer
{

constexpr ma_uint32 kSampleRate = 48000;
constexpr ma_uint64 kDecodeChunkFrames = 4096;

// Decodes an audio file to stereo float at kSampleRate and trims it to whole bars.
// Returns false and prints the reason when the file cannot be used.
inline bool loadLoop(const std::string& path, double bpm, double quantum, Loop& loop)
{
  ma_decoder_config config = ma_decoder_config_init(ma_format_f32, kChannels, kSampleRate);
  ma_decoder decoder;
  if (ma_decoder_init_file(path.c_str(), &config, &decoder) != MA_SUCCESS)
  {
    std::fprintf(stderr, "could not open loop file: %s\n", path.c_str());
    return false;
  }

  Loop loaded;
  loaded.sampleRate = kSampleRate;
  loaded.bpm = bpm;
  ma_uint64 read = 0;
  do
  {
    loaded.samples.resize((loaded.frames + kDecodeChunkFrames) * kChannels);
    ma_decoder_read_pcm_frames(
      &decoder, &loaded.samples[loaded.frames * kChannels], kDecodeChunkFrames, &read);
    loaded.frames += static_cast<std::size_t>(read);
  } while (read == kDecodeChunkFrames);
  ma_decoder_uninit(&decoder);
  loaded.samples.resize(loaded.frames * kChannels);

  loaded.beats = wholeBarBeats(loaded.frames, loaded.sampleRate, bpm, quantum);
  if (loaded.beats <= 0.0)
  {
    std::fprintf(stderr, "loop is shorter than one bar at %.1f BPM: %s\n", bpm, path.c_str());
    return false;
  }
  loop = std::move(loaded);
  return true;
}

// Plays a loop locked to the Link timeline. Its fields are touched only by the audio thread
// after start(), apart from `link`, whose audio-thread API is designed for this.
struct Player
{
  ableton::Link& link;
  const Loop& loop;
  double quantum;
  ableton::link::HostTimeFilter<ableton::Link::Clock> hostTimeFilter;
  double sampleTime = 0.0;
  std::chrono::microseconds outputLatency{0};
  ma_device device;

  Player(ableton::Link& link, const Loop& loop, double quantum)
    : link(link)
    , loop(loop)
    , quantum(quantum)
  {
  }

  bool start()
  {
    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.playback.format = ma_format_f32;
    config.playback.channels = kChannels;
    config.sampleRate = kSampleRate;
    config.dataCallback = &Player::callback;
    config.pUserData = this;
    if (ma_device_init(nullptr, &config, &device) != MA_SUCCESS)
    {
      std::fprintf(stderr, "could not open an audio output device\n");
      return false;
    }
    const double bufferedFrames =
      device.playback.internalPeriodSizeInFrames * device.playback.internalPeriods;
    outputLatency = std::chrono::microseconds(
      static_cast<long long>(bufferedFrames * 1e6 / device.playback.internalSampleRate));
    if (ma_device_start(&device) != MA_SUCCESS)
    {
      std::fprintf(stderr, "could not start the audio output device\n");
      ma_device_uninit(&device);
      return false;
    }
    return true;
  }

  void stop() { ma_device_uninit(&device); }

  void render(float* out, ma_uint32 frames)
  {
    const auto hostTime = hostTimeFilter.sampleTimeToHostTime(sampleTime);
    sampleTime += frames;
    const auto bufferStart = hostTime + outputLatency;
    const auto state = link.captureAudioSessionState();
    const double microsPerFrame = 1e6 / kSampleRate;
    for (ma_uint32 i = 0; i < frames; ++i)
    {
      const auto at = bufferStart
        + std::chrono::microseconds(static_cast<long long>(i * microsPerFrame));
      sampleAt(loop, framePosition(state.beatAtTime(at, quantum), loop), out + i * kChannels);
    }
  }

  static void callback(ma_device* device, void* output, const void*, ma_uint32 frames)
  {
    static_cast<Player*>(device->pUserData)->render(static_cast<float*>(output), frames);
  }
};

} // namespace daydreamer
