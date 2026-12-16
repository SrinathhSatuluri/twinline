// twl_clock.cpp                                                    -*-C++-*-
#include <twl_clock.h>

#include <twl_contract.h>

#include <ctime>

#if defined(__x86_64__) || defined(__i386__)
#include <cpuid.h>
#include <x86intrin.h>
#define TWL_CLOCK_HAS_TSC 1
#else
#define TWL_CLOCK_HAS_TSC 0
#endif

namespace twl {
namespace {

// 128-bit intermediates for exact fixed-point arithmetic. '__extension__'
// keeps -Wpedantic quiet about the GCC/Clang builtin type.
__extension__ typedef __int128          Int128;
__extension__ typedef unsigned __int128 UInt128;

Nanos readClock(clockid_t id) noexcept
{
    timespec ts{};
    ::clock_gettime(id, &ts);
    return static_cast<Nanos>(ts.tv_sec) * k_NANOS_PER_SECOND + ts.tv_nsec;
}

std::uint64_t readTicks() noexcept
{
#if TWL_CLOCK_HAS_TSC
    return __rdtsc();
#else
    // No TSC: fall back to the monotonic clock, one tick per nanosecond.
    return static_cast<std::uint64_t>(readClock(CLOCK_MONOTONIC));
#endif
}

} // namespace

Nanos MonotonicClock::now() const noexcept
{
    return readClock(CLOCK_MONOTONIC);
}

Nanos RealtimeClock::now() const noexcept
{
    return readClock(CLOCK_REALTIME);
}

bool TscClock::isInvariant() noexcept
{
#if TWL_CLOCK_HAS_TSC
    unsigned eax = 0;
    unsigned ebx = 0;
    unsigned ecx = 0;
    unsigned edx = 0;
    if (__get_cpuid(0x80000000U, &eax, &ebx, &ecx, &edx) == 0 || eax < 0x80000007U) {
        return false;
    }
    __get_cpuid(0x80000007U, &eax, &ebx, &ecx, &edx);
    return (edx & (1U << 8U)) != 0; // Intel SDM: "Invariant TSC available"
#else
    return false;
#endif
}

TscClock TscClock::calibrate(Nanos duration)
{
    TWL_ASSERT(duration > 0);

    const MonotonicClock mono;
    const Nanos          startNanos = mono.now();
    const std::uint64_t  startTicks = readTicks();
    Nanos                endNanos   = startNanos;
    while (endNanos - startNanos < duration) {
        endNanos = mono.now();
    }
    const std::uint64_t endTicks = readTicks();

    const auto elapsedNanos = static_cast<UInt128>(endNanos - startNanos);
    const auto elapsedTicks = static_cast<UInt128>(endTicks - startTicks);
    TWL_ASSERT_OPT(elapsedTicks > 0);

    const auto nanosPerTickQ32 = static_cast<std::uint64_t>((elapsedNanos << 32U) / elapsedTicks);
    const auto ticksPerSecond  = static_cast<std::uint64_t>(
        elapsedTicks * static_cast<UInt128>(k_NANOS_PER_SECOND) / elapsedNanos);
    return TscClock(endTicks, endNanos, nanosPerTickQ32, ticksPerSecond);
}

TscClock::TscClock(std::uint64_t anchorTicks, Nanos anchorNanos, std::uint64_t nanosPerTickQ32,
                   std::uint64_t ticksPerSecond) noexcept
    : d_anchorTicks(anchorTicks)
    , d_anchorNanos(anchorNanos)
    , d_nanosPerTickQ32(nanosPerTickQ32)
    , d_ticksPerSecond(ticksPerSecond)
{
}

Nanos TscClock::now() const noexcept
{
    // Signed difference: a read that lands just before the anchor (possible
    // when the thread migrates between cores) yields a small negative delta,
    // not a huge positive one.
    const auto ticks = static_cast<std::int64_t>(readTicks() - d_anchorTicks);
    const auto delta = static_cast<Nanos>(
        (static_cast<Int128>(ticks) * static_cast<Int128>(d_nanosPerTickQ32)) >> 32);
    return d_anchorNanos + delta;
}

std::uint64_t TscClock::ticksPerSecond() const noexcept
{
    return d_ticksPerSecond;
}

VirtualClock::VirtualClock(Nanos start) noexcept
    : d_now(start)
{
}

Nanos VirtualClock::now() const noexcept
{
    return d_now;
}

void VirtualClock::advance(Nanos delta)
{
    TWL_ASSERT(delta >= 0);
    d_now += delta;
}

void VirtualClock::set(Nanos time)
{
    TWL_ASSERT(time >= d_now);
    d_now = time;
}

} // namespace twl
