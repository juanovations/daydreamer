#pragma once

#include <string>

namespace daydreamer
{

// Renders one bar of `quantum` beats, filling cells up to the current phase.
// phase 0.0 shows "X..." and phase 2.5 of quantum 4 shows "XXX.".
inline std::string phaseBar(double phase, double quantum)
{
  const int cells = quantum < 1.0 ? 1 : static_cast<int>(quantum);
  int filled = static_cast<int>(phase) + 1;
  if (filled < 1) filled = 1;
  if (filled > cells) filled = cells;
  return std::string(filled, 'X') + std::string(cells - filled, '.');
}

} // namespace daydreamer
