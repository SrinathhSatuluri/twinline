// twl_contract.t.cpp                                               -*-C++-*-
#include <twl_contract.h>

#include <twltst_contract.h>
#include <twltst_testguard.h>

#include <gtest/gtest-spi.h>
#include <gtest/gtest.h>

#include <stdexcept>

// ============================================================================
//                                  TEST PLAN
// ----------------------------------------------------------------------------
// [1] Breathing test: a passing check at every level does nothing.
// [2] 'setHandler' returns the previous handler; null restores the default.
// [3] The negative-testing macros detect a failing check at each level.
// [4] A compiled-out level never evaluates its expression.
// [5] Inside a guarded test, an unexpected violation fails the test.
// ============================================================================

namespace {

class ContractTest : public twltst::GuardedTest {};

void countingHandler(const twl::ContractViolation&)
{
    throw twltst::ContractFailure{};
}

TEST_F(ContractTest, Case1Breathing)
{
    TWL_ASSERT_OPT(1 + 1 == 2);
    TWL_ASSERT(1 + 1 == 2);
    TWL_ASSERT_SAFE(1 + 1 == 2);
    EXPECT_TRUE(twl::k_CONTRACT_OPT_ENABLED);
    if (twl::k_CONTRACT_SAFE_ENABLED) {
        EXPECT_TRUE(twl::k_CONTRACT_DEFAULT_ENABLED);
    }
}

TEST_F(ContractTest, Case2HandlerInstallation)
{
    const twl::ContractHandler original = twl::ContractUtil::handler();
    EXPECT_EQ(twl::ContractUtil::setHandler(&countingHandler), original);
    EXPECT_EQ(twl::ContractUtil::handler(), &countingHandler);
    EXPECT_EQ(twl::ContractUtil::setHandler(nullptr), &countingHandler);
    EXPECT_EQ(twl::ContractUtil::handler(), &twl::ContractUtil::abortHandler);
    twl::ContractUtil::setHandler(original);
}

TEST_F(ContractTest, Case3NegativeTestingMacros)
{
    const auto failOpt     = [] { TWL_ASSERT_OPT(false); };
    const auto failDefault = [] { TWL_ASSERT(false); };
    const auto failSafe    = [] { TWL_ASSERT_SAFE(false); };
    const auto pass        = [] { TWL_ASSERT_SAFE(true); };

    TWLTST_EXPECT_CONTRACT_FAIL(OPT, failOpt());
    TWLTST_EXPECT_CONTRACT_FAIL(DEFAULT, failDefault());
    TWLTST_EXPECT_CONTRACT_FAIL(SAFE, failSafe());
    TWLTST_EXPECT_CONTRACT_PASS(SAFE, pass());
}

TEST_F(ContractTest, Case4DisabledLevelsAreNotEvaluated)
{
    int        calls = 0;
    const auto check = [&calls] {
        ++calls;
        return true;
    };
    TWL_ASSERT_SAFE(check());
    EXPECT_EQ(calls, twl::k_CONTRACT_SAFE_ENABLED ? 1 : 0);
    TWL_ASSERT(check());
    EXPECT_EQ(calls,
              (twl::k_CONTRACT_SAFE_ENABLED ? 1 : 0) + (twl::k_CONTRACT_DEFAULT_ENABLED ? 1 : 0));
}

TEST(ContractGuardTest, Case5UnexpectedViolationFailsTheTest)
{
    twltst::TestGuard guard;
    guard.disableGlobalAllocationCheck(); // GoogleTest's own reporting allocates
    EXPECT_NONFATAL_FAILURE(
        [] {
            try {
                TWL_ASSERT_OPT(2 + 2 == 5);
            }
            catch (const std::logic_error&) {
            }
        }(),
        "unexpected contract violation (OPT level): 2 + 2 == 5");
    guard.finish();
}

} // namespace
