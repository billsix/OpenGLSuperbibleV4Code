// StopWatch.h
// Stopwatch class for high resolution timing.
// Code by Richard S. Wright Jr.
// March 23, 1999
//
// Uses the monotonic clock of the C++ library, which a change of the system's
// time does not move.

#ifndef STOPWATCH_HEADER
#define STOPWATCH_HEADER

#include <chrono>

///////////////////////////////////////////////////////////////////////////////
// Simple Stopwatch class. Use this for high resolution timing
// purposes (or, even low resolution timings)
// Pretty self-explanitory....
// Reset(), or GetElapsedSeconds().
class CStopWatch {
 public:
  // Resets timer (difference) to zero
  void Reset(void) { m_LastCount = std::chrono::steady_clock::now(); }

  // Get elapsed time in seconds
  float GetElapsedSeconds(void) const {
    return std::chrono::duration<float>(std::chrono::steady_clock::now() -
                                        m_LastCount)
        .count();
  }

 protected:
  std::chrono::steady_clock::time_point m_LastCount =
      std::chrono::steady_clock::now();
};

#endif
