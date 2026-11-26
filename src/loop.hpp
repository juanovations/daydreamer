#pragma once

#include <cmath>
#include <cstddef>
#include <vector>

namespace daydreamer
{

constexpr int kChannels = 2;

// A decoded loop: interleaved stereo samples recorded at `bpm`.
// Only the first `beats` beats are played, so the loop always ends on a bar line.
struct Loop
{
  std::vector<float> samples;
  std::size_t frames = 0;
  double sampleRate = 0.0;
  double bpm = 0.0;
  double beats = 0.0;
};

// Whole bars that fit in `frames`, in beats. Returns 0 when not even one bar fits.
inline double wholeBarBeats(std::size_t frames, double sampleRate, double bpm, double quantum)
{
  const double beatsInFile = static_cast<double>(frames) / sampleRate * bpm / 60.0;
  return std::floor(beatsInFile / quantum + 1e-9) * quantum;
}

// Frame position in the loop for a Link beat. Negative beats wrap the same way as positive ones,
// so loop beat 0 always lands on a bar line of the Link session.
inline double framePosition(double beat, const Loop& loop)
{
  const double loopBeat = beat - std::floor(beat / loop.beats) * loop.beats;
  return loopBeat * loop.sampleRate * 60.0 / loop.bpm;
}

// Writes one stereo frame at a fractional position, interpolating linearly between neighbours.
inline void sampleAt(const Loop& loop, double position, float* out)
{
  const auto playable = static_cast<std::size_t>(loop.beats * loop.sampleRate * 60.0 / loop.bpm);
  const auto first = static_cast<std::size_t>(position) % playable;
  const auto second = (first + 1) % playable;
  const auto fraction = static_cast<float>(position - std::floor(position));
  for (int channel = 0; channel < kChannels; ++channel)
  {
    const float a = loop.samples[first * kChannels + channel];
    const float b = loop.samples[second * kChannels + channel];
    out[channel] = a + (b - a) * fraction;
  }
}

} // namespace daydreamer
