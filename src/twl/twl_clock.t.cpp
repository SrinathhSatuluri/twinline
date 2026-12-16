// twl_clock.t.cpp                                                  -*-C++-*-
#include <twl_clock.h>

#include <twltst_contract.h>
#include <twltst_testguard.h>

#include <gtest/gtest.h>

// ============================================================================
//                                  TEST PLAN
// ----------------------------------------------------------------------------
// [1] Breathing test: 'VirtualClock' starts where told and moves when told.
// [2] 'VirtualClock' rejects negative advances and backwards jumps.
// [3] 'MonotonicClock' never goes backwards.
// [4] 'RealtimeClock' reports a plausible wall-clock time.
// [5] 'TscClock' calibrates and roughly tracks 'MonotonicClock'.
// [6] Code written against the 'Clock' concept accepts any clock.
// ============================================================================

namespace {

class ClockTest : public twltst::GuardedTest {};

/// An example of injected time: a deadline check that never reads a clock
/// itself.
template <twl::Clock CLOCK> bool hasExpired(const CLOCK& clock, twl::Nanos deadline)
{
    return clock.now() >= deadline;
}

TEST_F(ClockTest, Case1Breathing)
{
    twl::VirtualClock clock(100);
    EXPECT_EQ(clock.now(), 100);
    clock.advance(25);
    EXPECT_EQ(clock.now(), 125);
    clock.set(1'000);
    EXPECT_EQ(clock.now(), 1'000);
    clock.advance(0);
    EXPECT_EQ(clock.now(), 1'000);
}

TEST_F(ClockTest, Case2VirtualClockContracts)
{
    twl::VirtualClock clock(50);
    TWLTST_EXPECT_CONTRACT_FAIL(DEFAULT, clock.advance(-1));
    TWLTST_EXPECT_CONTRACT_FAIL(DEFAULT, clock.set(49));
    TWLTST_EXPECT_CONTRACT_PASS(DEFAULT, clock.set(50));
    TWLTST_EXPECT_CONTRACT_PASS(DEFAULT, clock.advance(0));
}

TEST_F(ClockTest, Case3MonotonicNeverDecreases)
{
    const twl::MonotonicClock clock;
    twl::Nanos                previous = clock.now();
    for (int i = 0; i < 10'000; ++i) {
        const twl::Nanos current = clock.now();
        ASSERT_GE(current, previous);
        previous = current;
    }
}

TEST_F(ClockTest, Case4RealtimeIsPlausible)
{
    // 2020-01-01T00:00:00Z in nanoseconds since the Unix epoch.
    constexpr twl::Nanos k_2020 = 1'577'836'800LL * twl::k_NANOS_PER_SECOND;
    EXPECT_GT(twl::RealtimeClock().now(), k_2020);
}

TEST_F(ClockTest, Case5TscClockTracksMonotonic)
{
    if (!twl::TscClock::isInvariant()) {
        GTEST_SKIP() << "no invariant TSC on this CPU";
    }
    const twl::TscClock tsc = twl::TscClock::calibrate(5 * twl::k_NANOS_PER_MILLI);
    EXPECT_GT(tsc.ticksPerSecond(), 0U);

    const twl::MonotonicClock mono;
    const twl::Nanos          tscStart  = tsc.now();
    const twl::Nanos          monoStart = mono.now();
    twl::Nanos                previous  = tscStart;
    while (mono.now() - monoStart < 20 * twl::k_NANOS_PER_MILLI) {
        const twl::Nanos current = tsc.now();
        ASSERT_GE(current, previous);
        previous = current;
    }
    const twl::Nanos tscElapsed  = tsc.now() - tscStart;
    const twl::Nanos monoElapsed = mono.now() - monoStart;
    // A loose bound: this checks the conversion, not the machine's tuning.
    EXPECT_GT(tscElapsed, monoElapsed / 2);
    EXPECT_LT(tscElapsed, monoElapsed * 2);
}

TEST_F(ClockTest, Case6ClockConcept)
{
    twl::VirtualClock clock;
    EXPECT_FALSE(hasExpired(clock, 10));
    clock.advance(10);
    EXPECT_TRUE(hasExpired(clock, 10));
    EXPECT_FALSE(hasExpired(twl::MonotonicClock(), INT64_MAX));
}

} // namespace
