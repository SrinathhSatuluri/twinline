// twltst_testguard.h                                               -*-C++-*-
#ifndef INCLUDED_TWLTST_TESTGUARD
#define INCLUDED_TWLTST_TESTGUARD

//@PURPOSE: Provide a guard that sets up and checks each test's environment.
//
//@CLASSES:
//  twltst::TestGuard:              per-test environment and end-of-test checks
//  twltst::GuardedTest:            GoogleTest fixture that wraps a TestGuard
//  twltst::GlobalAllocationScope:  counts global 'operator new' calls in a scope
//
//@DESCRIPTION: Modelled on BlazingMQ's 'bmqtst::TestGuard'. For its
// lifetime a 'TestGuard':
//: o provides a 'CountingResource' through 'resource()'; pass it to every
//:   object under test
//: o installs a second 'CountingResource' as the 'std::pmr' default
//:   resource, so code that silently falls back to the default is caught
//: o snapshots this thread's count of global 'operator new' calls
//: o installs a contract handler that fails the test and throws, so a broken
//:   precondition stops the test instead of running into undefined behaviour
//
// 'finish()' then fails the test if:
//: o the test resource has blocks still in use (a leak) or saw a
//:   deallocation with the wrong size or alignment
//: o anything used the default resource (unless
//:   'disableDefaultResourceCheck()' was called)
//: o this thread called global 'operator new' (unless
//:   'disableGlobalAllocationCheck()' was called)
//
// The global check is what makes "no allocation on the hot path" a property
// of every component test. It counts only the test's own thread, so other
// threads (and GoogleTest's own bookkeeping outside the test body) don't
// interfere. This library replaces the global 'operator new' and 'operator
// delete' to do the counting; they forward to 'malloc' and 'free', so the
// sanitizers still see every allocation. See
// 'TWLTST_GLOBAL_ALLOCATION_COUNTING' for the builds where that isn't
// possible.

#include <twltst_countingresource.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <memory_resource>
#include <optional>

namespace twl {
struct ContractViolation;
}

// Clang's ThreadSanitizer and MemorySanitizer runtimes define the global
// 'operator new' themselves (statically), so it can't be replaced there. In
// those builds global allocations aren't counted and the global check is
// skipped; it still runs in every other preset (GCC's TSan allows it).
#if defined(__clang__) && defined(__has_feature)
#if __has_feature(thread_sanitizer) || __has_feature(memory_sanitizer)
#define TWLTST_GLOBAL_ALLOCATION_COUNTING 0
#endif
#endif
#ifndef TWLTST_GLOBAL_ALLOCATION_COUNTING
#define TWLTST_GLOBAL_ALLOCATION_COUNTING 1
#endif

namespace twltst {

/// True if this build counts global 'operator new' calls.
inline constexpr bool k_GLOBAL_ALLOCATION_COUNTING = TWLTST_GLOBAL_ALLOCATION_COUNTING != 0;

/// Return the number of global 'operator new' calls made by this thread
/// (always 0 when 'k_GLOBAL_ALLOCATION_COUNTING' is false).
[[nodiscard]] std::uint64_t threadGlobalAllocations() noexcept;

class GlobalAllocationScope {
  public:
    GlobalAllocationScope() noexcept;

    /// Return the global allocations this thread made since construction.
    [[nodiscard]] std::uint64_t allocations() const noexcept;

  private:
    std::uint64_t d_start;
};

class TestGuard {
  public:
    TestGuard();
    ~TestGuard();

    TestGuard(const TestGuard&)            = delete;
    TestGuard& operator=(const TestGuard&) = delete;
    TestGuard(TestGuard&&)                 = delete;
    TestGuard& operator=(TestGuard&&)      = delete;

    /// Return the resource to pass to objects under test.
    [[nodiscard]] std::pmr::memory_resource* resource() noexcept;
    [[nodiscard]] CountingResource&          testResource() noexcept;
    [[nodiscard]] CountingResource&          defaultResource() noexcept;

    void disableDefaultResourceCheck() noexcept;
    void disableGlobalAllocationCheck() noexcept;

    /// Run the end-of-test checks, reporting failures to GoogleTest. Only
    /// the first call checks anything.
    void finish();

  private:
    static void failingContractHandler(const twl::ContractViolation& violation);

    CountingResource           d_testResource{"test"};
    CountingResource           d_defaultResource{"default"};
    std::pmr::memory_resource* d_previousDefault;
    void (*d_previousHandler)(const twl::ContractViolation&);
    GlobalAllocationScope d_globalScope;
    bool                  d_checkDefault = true;
    bool                  d_checkGlobal  = true;
    bool                  d_finished     = false;
};

/// GoogleTest fixture running each test inside a 'TestGuard'.
class GuardedTest : public ::testing::Test {
  protected:
    void SetUp() override;
    void TearDown() override;

    [[nodiscard]] TestGuard&                 guard();
    [[nodiscard]] std::pmr::memory_resource* resource();

  private:
    std::optional<TestGuard> d_guard;
};

} // namespace twltst

#endif
