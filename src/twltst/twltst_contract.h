// twltst_contract.h                                                -*-C++-*-
#ifndef INCLUDED_TWLTST_CONTRACT
#define INCLUDED_TWLTST_CONTRACT

//@PURPOSE: Provide macros for negative testing of contract checks.
//
//@MACROS:
//  TWLTST_EXPECT_CONTRACT_FAIL(LEVEL, EXPR): EXPR must violate a contract
//  TWLTST_EXPECT_CONTRACT_PASS(LEVEL, EXPR): EXPR must not violate one
//
//@CLASSES:
//  twltst::ContractFailure:          exception thrown by the test handler
//  twltst::ScopedThrowingContractHandler: RAII installer of that handler
//
//@DESCRIPTION: The counterpart of BlazingMQ's 'BMQTST_ASSERT_SAFE_FAIL'
// family. 'LEVEL' is 'SAFE', 'DEFAULT' or 'OPT'. When that level is compiled
// out of the current build, the macro does nothing: a release build can't
// check a SAFE precondition, so the test is skipped rather than failed.
//..
//  TWLTST_EXPECT_CONTRACT_FAIL(SAFE, view.sequenceOf(view.messageCount()));
//  TWLTST_EXPECT_CONTRACT_PASS(SAFE, view.sequenceOf(0));
//..

#include <twl_contract.h>

#include <gtest/gtest.h>

namespace twltst {

struct ContractFailure {
    twl::ContractViolation d_violation;
};

class ScopedThrowingContractHandler {
  public:
    ScopedThrowingContractHandler() noexcept;
    ~ScopedThrowingContractHandler();

    ScopedThrowingContractHandler(const ScopedThrowingContractHandler&)            = delete;
    ScopedThrowingContractHandler& operator=(const ScopedThrowingContractHandler&) = delete;
    ScopedThrowingContractHandler(ScopedThrowingContractHandler&&)                 = delete;
    ScopedThrowingContractHandler& operator=(ScopedThrowingContractHandler&&)      = delete;

  private:
    twl::ContractHandler d_previous;
};

} // namespace twltst

#define TWLTST_CONTRACT_RUN_(LEVEL, EXPR, EXPECT_FIRE)                                             \
    do {                                                                                           \
        if constexpr (::twl::k_CONTRACT_##LEVEL##_ENABLED) {                                       \
            bool twltstFired = false;                                                              \
            try {                                                                                  \
                const ::twltst::ScopedThrowingContractHandler twltstHandler;                       \
                static_cast<void>(EXPR);                                                           \
            }                                                                                      \
            catch (const ::twltst::ContractFailure&) {                                             \
                twltstFired = true;                                                                \
            }                                                                                      \
            EXPECT_EQ(twltstFired, (EXPECT_FIRE))                                                  \
                << ((EXPECT_FIRE) ? "expected" : "unexpected") << " " #LEVEL                       \
                << " contract violation from: " #EXPR;                                             \
        }                                                                                          \
    } while (false)

#define TWLTST_EXPECT_CONTRACT_FAIL(LEVEL, EXPR) TWLTST_CONTRACT_RUN_(LEVEL, EXPR, true)
#define TWLTST_EXPECT_CONTRACT_PASS(LEVEL, EXPR) TWLTST_CONTRACT_RUN_(LEVEL, EXPR, false)

#endif
