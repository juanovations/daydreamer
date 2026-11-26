#include "phase_bar.hpp"
#include "player.hpp"

#include <ableton/Link.hpp>

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <thread>

namespace
{

constexpr auto kStatusInterval = std::chrono::milliseconds(20);

std::atomic<bool> running{true};

void stop(int) { running = false; }

const char* argOr(int argc, char** argv, const std::string& flag, const char* fallback)
{
  for (int i = 1; i + 1 < argc; ++i)
  {
    if (flag == argv[i])
    {
      return argv[i + 1];
    }
  }
  return fallback;
}

double numberOr(int argc, char** argv, const std::string& flag, double fallback)
{
  const char* value = argOr(argc, argv, flag, nullptr);
  return value ? std::atof(value) : fallback;
}

int usage()
{
  std::fprintf(stderr,
    "usage: daydreamer [--tempo 20-999] [--quantum 1-16] [--loop FILE --loop-bpm 30-300]\n");
  return 2;
}

void printStatus(ableton::Link& link, double quantum)
{
  const auto now = link.clock().micros();
  const auto state = link.captureAppSessionState();
  std::printf("\rpeers %zu | tempo %6.2f | beat %8.2f | %s ", link.numPeers(), state.tempo(),
    state.beatAtTime(now, quantum),
    daydreamer::phaseBar(state.phaseAtTime(now, quantum), quantum).c_str());
  std::fflush(stdout);
}

} // namespace

int main(int argc, char** argv)
{
  const double tempo = numberOr(argc, argv, "--tempo", 120.0);
  const double quantum = numberOr(argc, argv, "--quantum", 4.0);
  const char* loopPath = argOr(argc, argv, "--loop", nullptr);
  const double loopBpm = numberOr(argc, argv, "--loop-bpm", 0.0);
  if (tempo < 20.0 || tempo > 999.0 || quantum < 1.0 || quantum > 16.0)
  {
    return usage();
  }
  if (loopPath && (loopBpm < 30.0 || loopBpm > 300.0))
  {
    return usage();
  }

  daydreamer::Loop loop;
  if (loopPath && !daydreamer::loadLoop(loopPath, loopBpm, quantum, loop))
  {
    return 1;
  }

  std::signal(SIGINT, stop);
  std::signal(SIGTERM, stop);

  ableton::Link link(tempo);
  link.enable(true);

  std::unique_ptr<daydreamer::Player> player;
  if (loopPath)
  {
    player = std::make_unique<daydreamer::Player>(link, loop, quantum);
    if (!player->start())
    {
      return 1;
    }
    std::printf("Playing %s (%.0f beats at %.1f BPM)\n", loopPath, loop.beats, loopBpm);
  }
  std::printf("Daydreamer joined Link. Ctrl+C to quit.\n");

  while (running)
  {
    printStatus(link, quantum);
    std::this_thread::sleep_for(kStatusInterval);
  }

  if (player)
  {
    player->stop();
  }
  link.enable(false);
  std::printf("\n");
  return 0;
}
