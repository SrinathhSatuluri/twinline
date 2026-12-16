// twltst_testguard.t.cpp                                           -*-C++-*-
#include <twltst_testguard.h>

#include <gtest/gtest-spi.h>
#include <gtest/gtest.h>

#include <atomic>
#include <memory_resource>
#include <new>
#include <string>
#include <thread>
#include <vector>

// ============================================================================
//                                  TEST PLAN
// ----------------------------------------------------------------------------
// The guard is tested with plain TEST (not GuardedTest), checking that each
// failure it should report is reported exactly once.
//
// [1] Breathing test: a clean test passes; the test resource counts.
// [2] A leak from the test resource is reported.
// [3] Use of the default resource is reported.
// [4] A global 'operator new' call on the test thread is reported.
// [5] Disabled checks report nothing.
// [6] A deallocation with the wrong size is reported.
// [7] Global allocations on other threads are not counted.
// [8] Regression: the standard library's pmr::string frees with the size it
//     allocated. libc++ 18 doesn't (it allocates n+1 and frees n); the msan
//     preset uses libc++ 19 for that reason. See
//     docs/decisions/0002-libcxx-19-for-msan.md.
// ============================================================================

namespace {

TEST(TestGuardTest, Case1Breathing)
{
    twltst::TestGuard guard;
    void*             p = guard.resource()->allocate(64, 16);
    EXPECT_EQ(guard.testResource().numBlocksInUse(), 1U);
    EXPECT_EQ(guard.testResource().numBytesInUse(), 64U);
    guard.resource()->deallocate(p, 64, 16);
    EXPECT_EQ(guard.testResource().numAllocations(), 1U);
    EXPECT_EQ(guard.testResource().numDeallocations(), 1U);
    EXPECT_EQ(guard.testResource().numBytesInUse(), 0U);
    guard.finish();
}

TEST(TestGuardTest, Case2DetectsLeak)
{
    twltst::TestGuard guard;
    guard.disableGlobalAllocationCheck(); // GoogleTest's checker allocates
    void* p = guard.resource()->allocate(16);
    EXPECT_NONFATAL_FAILURE(guard.finish(), "memory leak: 1 block(s), 16 byte(s)");
    guard.resource()->deallocate(p, 16);
}

TEST(TestGuardTest, Case3DetectsDefaultResourceUse)
{
    twltst::TestGuard guard;
    guard.disableGlobalAllocationCheck();
    {
        std::pmr::vector<int> v; // falls back to the default resource
        v.push_back(1);
    }
    EXPECT_NONFATAL_FAILURE(guard.finish(), "default resource used 1 time(s)");
}

TEST(TestGuardTest, Case4DetectsGlobalAllocation)
{
    if (!twltst::k_GLOBAL_ALLOCATION_COUNTING) {
        GTEST_SKIP() << "global allocation counting unavailable in this build";
    }
    // A direct call: a new-expression paired with delete may be elided by
    // the compiler. GoogleTest's checker allocates too before 'finish' runs,
    // so the count in the message is at least 1; only the prefix is matched.
    twltst::TestGuard guard;
    void*             p = ::operator new(16);
    ::operator delete(p);
    EXPECT_NONFATAL_FAILURE(guard.finish(), "global operator new called");
}

TEST(TestGuardTest, Case5DisabledChecks)
{
    twltst::TestGuard guard;
    guard.disableDefaultResourceCheck();
    guard.disableGlobalAllocationCheck();
    {
        std::pmr::vector<int> v;
        v.push_back(1);
        auto* q = new int(7);
        delete q;
    }
    guard.finish(); // must report nothing
}

TEST(TestGuardTest, Case6DetectsMismatchedDeallocation)
{
    twltst::TestGuard guard;
    guard.disableGlobalAllocationCheck();
    void* p = guard.resource()->allocate(32);
    guard.resource()->deallocate(p, 16);
    EXPECT_NONFATAL_FAILURE(guard.finish(), "wrong size or alignment");
}

TEST(TestGuardTest, Case7OtherThreadsAreNotCounted)
{
    std::atomic<int> stage{0};
    std::thread      worker([&stage] {
        while (stage.load(std::memory_order_acquire) != 1) {
        }
        std::vector<int> const v(1000); // global allocation on another thread
        stage.store(2, std::memory_order_release);
    });

    {
        const twltst::GlobalAllocationScope scope;
        stage.store(1, std::memory_order_release);
        while (stage.load(std::memory_order_acquire) != 2) {
        }
        EXPECT_EQ(scope.allocations(), 0U);
    }
    worker.join();
}

} // namespace

namespace {

TEST(TestGuardTest, Case8StandardLibraryFreesWithAllocatedSize)
{
    twltst::TestGuard guard;
    {
        // Long enough to leave the small-string buffer.
        const std::pmr::string text("gap: expected sequence 10, got 12", guard.resource());
        const std::pmr::string copy(text, guard.resource());
        EXPECT_EQ(copy, text);
    }
    EXPECT_EQ(guard.testResource().numMismatches(), 0U);
    guard.finish();
}

} // namespace
