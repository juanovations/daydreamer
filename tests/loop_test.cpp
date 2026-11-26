#include "../src/loop.hpp"

#include <cmath>
#include <cstdio>

namespace
{

int failures = 0;

void expectNear(double got, double want, const char* name)
{
  if (std::fabs(got - want) > 1e-6)
  {
    std::printf("FAIL %s: got %f, want %f\n", name, got, want);
    ++failures;
  }
}

// One bar of 4 beats at 60 BPM and 4 frames per second: each frame holds its own index.
daydreamer::Loop rampLoop()
{
  daydreamer::Loop loop;
  loop.sampleRate = 4.0;
  loop.bpm = 60.0;
  loop.frames = 18; // 4.5 beats in the file, only 4 are played
  loop.beats = 4.0;
  for (std::size_t i = 0; i < loop.frames; ++i)
  {
    loop.samples.push_back(static_cast<float>(i));
    loop.samples.push_back(static_cast<float>(i) * -1.0f);
  }
  return loop;
}

} // namespace

int main()
{
  using namespace daydreamer;

  expectNear(wholeBarBeats(18, 4.0, 60.0, 4.0), 4.0, "partial bar is dropped");
  expectNear(wholeBarBeats(32, 4.0, 60.0, 4.0), 8.0, "exact two bars are kept");
  expectNear(wholeBarBeats(10, 4.0, 60.0, 4.0), 0.0, "less than a bar gives zero");
  expectNear(wholeBarBeats(480000, 48000.0, 120.0, 4.0), 20.0, "10 s at 120 BPM is 5 bars");

  const Loop loop = rampLoop();
  expectNear(framePosition(0.0, loop), 0.0, "beat 0 is the loop start");
  expectNear(framePosition(1.5, loop), 6.0, "beat 1.5 is frame 6");
  expectNear(framePosition(5.0, loop), 4.0, "beat 5 wraps to frame 4");
  expectNear(framePosition(-1.0, loop), 12.0, "beat -1 wraps to the last beat");

  float frame[kChannels];
  sampleAt(loop, 2.25, frame);
  expectNear(frame[0], 2.25, "left channel interpolates");
  expectNear(frame[1], -2.25, "right channel interpolates");
  sampleAt(loop, 15.5, frame);
  expectNear(frame[0], 7.5, "last played frame blends back to the start");

  if (failures == 0) std::printf("loop_test: all passed\n");
  return failures == 0 ? 0 : 1;
}
