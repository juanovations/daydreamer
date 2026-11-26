#include "phase_bar.hpp"

#include <ableton/Link.hpp>

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

namespace
{

std::atomic<bool> running{true};

void stop(int) { running = false; }

double argOr(int argc, char** argv, const std::string& flag, double fallback)
{
  for (int i = 1; i + 1 < argc; ++i)
  {
    if (flag == argv[i])
    {
      return std::atof(argv[i + 1]);
    }
  }
  return fallback;
}

} // namespace

int main(int argc, char** argv)
{
  const double tempo = argOr(argc, argv, "--tempo", 120.0);
  const double quantum = argOr(argc, argv, "--quantum", 4.0);
  if (tempo < 20.0 || tempo > 999.0 || quantum < 1.0 || quantum > 16.0)
  {
    std::fprintf(stderr, "usage: daydreamer [--tempo 20-999] [--quantum 1-16]\n");
    return 2;
  }

  std::signal(SIGINT, stop);
  std::signal(SIGTERM, stop);

  ableton::Link link(tempo);
  link.enable(true);
  std::printf("Daydreamer joined Link. Ctrl+C to quit.\n");

  while (running)
  {
    const auto now = link.clock().micros();
    const auto state = link.captureAppSessionState();
    std::printf("\rpeers %zu | tempo %6.2f | beat %8.2f | %s ", link.numPeers(),
      state.tempo(), state.beatAtTime(now, quantum),
      daydreamer::phaseBar(state.phaseAtTime(now, quantum), quantum).c_str());
    std::fflush(stdout);
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
  }

  link.enable(false);
  std::printf("\n");
  return 0;
}
