// twl_log.t.cpp                                                    -*-C++-*-
#include <twl_log.h>

#include <twltst_scopedlogobserver.h>
#include <twltst_testguard.h>

#include <gtest/gtest.h>

#include <string>

// ============================================================================
//                                  TEST PLAN
// ----------------------------------------------------------------------------
// [1] Breathing test: an observer captures a record's severity, category
//     and formatted message.
// [2] Records below the observer's minimum are not captured, and the
//     previous threshold returns when the observer goes away.
// [3] Long messages are truncated, never overflowed.
// [4] Nested observers restore their predecessor.
// [5] Writing a record doesn't allocate.
// ============================================================================

namespace {

class LogTest : public twltst::GuardedTest {};

/// An observer that only counts, to measure 'write' on its own.
class CountingObserver : public twl::LogObserver {
  public:
    void publish(const twl::LogRecord&) override { ++d_count; }
    int  d_count = 0;
};

TEST_F(LogTest, Case1Breathing)
{
    twltst::ScopedLogObserver const observer(resource());
    TWL_LOG_WARN("arbiter", "gap: expected %d got %d", 10, 12);

    ASSERT_EQ(observer.size(), 1U);
    const twltst::ScopedLogObserver::Record record = observer.record(0);
    EXPECT_EQ(record.d_severity, twl::Severity::e_WARN);
    EXPECT_EQ(record.d_category, "arbiter");
    EXPECT_EQ(record.d_message, "gap: expected 10 got 12");
    EXPECT_TRUE(observer.contains("expected 10"));
    EXPECT_EQ(observer.count(twl::Severity::e_WARN), 1U);
    EXPECT_EQ(observer.count(twl::Severity::e_ERROR), 0U);
}

TEST_F(LogTest, Case2Threshold)
{
    const twl::Severity before = twl::Log::threshold();
    {
        twltst::ScopedLogObserver const observer(resource(), twl::Severity::e_WARN);
        TWL_LOG_DEBUG("test", "dropped");
        TWL_LOG_INFO("test", "dropped");
        TWL_LOG_ERROR("test", "kept");
        EXPECT_EQ(observer.size(), 1U);
        EXPECT_TRUE(observer.contains("kept"));
    }
    EXPECT_EQ(twl::Log::threshold(), before);
}

TEST_F(LogTest, Case3Truncation)
{
    twltst::ScopedLogObserver const observer(resource());
    char                            longText[2 * twl::Log::k_MAX_MESSAGE];
    for (char& c : longText) {
        c = 'x';
    }
    longText[sizeof longText - 1] = '\0';
    TWL_LOG_INFO("test", "%s", longText);
    ASSERT_EQ(observer.size(), 1U);
    EXPECT_EQ(observer.record(0).d_message.size(),
              static_cast<std::size_t>(twl::Log::k_MAX_MESSAGE - 1));
}

TEST_F(LogTest, Case4NestedObservers)
{
    twltst::ScopedLogObserver const outer(resource());
    {
        twltst::ScopedLogObserver const inner(resource());
        TWL_LOG_INFO("test", "inner");
        EXPECT_EQ(inner.size(), 1U);
    }
    TWL_LOG_INFO("test", "outer");
    EXPECT_EQ(outer.size(), 1U);
    EXPECT_TRUE(outer.contains("outer"));
}

TEST_F(LogTest, Case5WritingDoesNotAllocate)
{
    CountingObserver        observer;
    twl::LogObserver* const previous = twl::Log::setObserver(&observer);
    {
        const twltst::GlobalAllocationScope scope;
        TWL_LOG_WARN("test", "value %d", 42);
        EXPECT_EQ(scope.allocations(), 0U);
    }
    twl::Log::setObserver(previous);
    EXPECT_EQ(observer.d_count, 1);
}

} // namespace
