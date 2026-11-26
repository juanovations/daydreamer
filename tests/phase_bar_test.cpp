#include "../src/phase_bar.hpp"

#include <cstdio>
#include <string>

namespace
{

int failures = 0;

void expect(const std::string& got, const std::string& want, const char* name)
{
  if (got != want)
  {
    std::printf("FAIL %s: got \"%s\", want \"%s\"\n", name, got.c_str(), want.c_str());
    ++failures;
  }
}

} // namespace

int main()
{
  using daydreamer::phaseBar;
  expect(phaseBar(0.0, 4.0), "X...", "first beat of a 4-beat bar");
  expect(phaseBar(2.5, 4.0), "XXX.", "mid third beat");
  expect(phaseBar(3.99, 4.0), "XXXX", "last beat");
  expect(phaseBar(7.0, 4.0), "XXXX", "phase past the bar is clamped");
  expect(phaseBar(-1.0, 4.0), "X...", "negative phase is clamped");
  expect(phaseBar(0.0, 0.5), "X", "quantum under one beat shows one cell");
  if (failures == 0) std::printf("phase_bar_test: all passed\n");
  return failures == 0 ? 0 : 1;
}
