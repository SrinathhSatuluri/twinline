// twl_clock.h                                                      -*-C++-*-
#ifndef INCLUDED_TWL_CLOCK
#define INCLUDED_TWL_CLOCK

//@PURPOSE: Provide injectable clocks with one integer time representation.
//
//@CLASSES:
//  twl::Nanos:          signed 64-bit count of nanoseconds
//  twl::Clock:          concept satisfied by every clock
//  twl::MonotonicClock: CLOCK_MONOTONIC; for intervals and timeouts
//  twl::RealtimeClock:  CLOCK_REALTIME; for correlating with exchange time
//  twl::TscClock:       calibrated time-stamp counter; cheapest to read
//  twl::VirtualClock:   advanced by hand; for tests and simulation
//
//@DESCRIPTION: Code never reads the time directly. It is given a clock, as
// a template parameter constrained by 'twl::Clock', and calls 'now()'. This
// is BlazingMQ's "time is injected" paradigm ('bmqtst::MockTime'), done with
// static polymorphism so the hot path has no virtual call. 'VirtualClock' is
// what makes deterministic simulation possible.
//
// Time is an integer number of nanoseconds, never floating point; the TSC
// conversion uses a 32.32 fixed-point multiplier.

#include <concepts>
#include <cstdint>

namespace twl {

using Nanos = std::int64_t;

inline constexpr Nanos k_NANOS_PER_MICRO  = 1'000;
inline constexpr Nanos k_NANOS_PER_MILLI  = 1'000'000;
inline constexpr Nanos k_NANOS_PER_SECOND = 1'000'000'000;

template <class CLOCK>
concept Clock = requires(const CLOCK& clock) {
    { clock.now() } -> std::same_as<Nanos>;
};

class MonotonicClock {
  public:
    [[nodiscard]] Nanos now() const noexcept;
};

class RealtimeClock {
  public:
    /// Return nanoseconds since the Unix epoch.
    [[nodiscard]] Nanos now() const noexcept;
};

class TscClock {
  public:
    /// Return true if this CPU reports an invariant TSC (constant rate
    /// across P-states and C-states). Without it, 'TscClock' is not a
    /// trustworthy clock.
    [[nodiscard]] static bool isInvariant() noexcept;

    /// Measure the TSC rate against 'MonotonicClock' for at least the
    /// specified `duration` and return a calibrated clock anchored to the
    /// monotonic clock. The behavior is undefined unless 'duration > 0'.
    [[nodiscard]] static TscClock calibrate(Nanos duration);

    [[nodiscard]] Nanos now() const noexcept;

    /// Return the measured TSC frequency in ticks per second.
    [[nodiscard]] std::uint64_t ticksPerSecond() const noexcept;

  private:
    TscClock(std::uint64_t anchorTicks, Nanos anchorNanos, std::uint64_t nanosPerTickQ32,
             std::uint64_t ticksPerSecond) noexcept;

    std::uint64_t d_anchorTicks;
    Nanos         d_anchorNanos;
    std::uint64_t d_nanosPerTickQ32; // nanoseconds per tick, 32.32 fixed point
    std::uint64_t d_ticksPerSecond;
};

class VirtualClock {
  public:
    explicit VirtualClock(Nanos start = 0) noexcept;

    [[nodiscard]] Nanos now() const noexcept;

    /// Move time forward by the specified `delta`. The behavior is
    /// undefined unless 'delta >= 0'.
    void advance(Nanos delta);

    /// Set time to the specified `time`. The behavior is undefined unless
    /// 'time >= now()': virtual time never runs backwards.
    void set(Nanos time);

  private:
    Nanos d_now;
};

static_assert(Clock<MonotonicClock>);
static_assert(Clock<RealtimeClock>);
static_assert(Clock<TscClock>);
static_assert(Clock<VirtualClock>);

} // namespace twl

#endif
