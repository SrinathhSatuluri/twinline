// twl_contract.h                                                   -*-C++-*-
#ifndef INCLUDED_TWL_CONTRACT
#define INCLUDED_TWL_CONTRACT

//@PURPOSE: Provide leveled precondition checks with a replaceable handler.
//
//@MACROS:
//  TWL_ASSERT_SAFE(X):   checked only when TWL_CONTRACT_LEVEL is SAFE
//  TWL_ASSERT(X):        checked when the level is SAFE or DEFAULT
//  TWL_ASSERT_OPT(X):    always checked (cheap checks guarding disaster)
//
//@CLASSES:
//  twl::ContractViolation: description of a failed check
//  twl::ContractUtil:      handler installation and failure reporting
//
//@DESCRIPTION: The three levels follow the BDE/BlazingMQ model
// ('BSLS_ASSERT_SAFE', 'BSLS_ASSERT', 'BSLS_ASSERT_OPT'). Expensive checks
// use the SAFE level and are compiled out of the release preset, so the hot
// path pays nothing for them; the release preset keeps only OPT checks.
//
// The build selects the level by defining exactly one of
// 'TWL_CONTRACT_LEVEL_SAFE', 'TWL_CONTRACT_LEVEL_DEFAULT' or
// 'TWL_CONTRACT_LEVEL_OPT' (see the 'TWL_CONTRACT_LEVEL' CMake option). With
// none defined, DEFAULT is used.
//
// A failed check calls the installed handler. The default handler writes the
// violation to stderr and aborts. Test drivers install a handler that throws,
// so negative tests can verify that a precondition really fires (see
// 'twltst_contract.h'). Because a handler may throw, a function with a
// narrow contract (one that has preconditions) must not be declared
// 'noexcept': the "Lakos rule".
//
// When a level is compiled out, its expression is still type-checked but
// never evaluated.

namespace twl {

enum class ContractLevel : unsigned char { e_OPT, e_DEFAULT, e_SAFE };

const char* toAscii(ContractLevel level) noexcept;

struct ContractViolation {
    const char*   d_expression;
    const char*   d_file;
    int           d_line;
    ContractLevel d_level;
};

using ContractHandler = void (*)(const ContractViolation&);

#if defined(TWL_CONTRACT_LEVEL_SAFE)
inline constexpr bool k_CONTRACT_SAFE_ENABLED    = true;
inline constexpr bool k_CONTRACT_DEFAULT_ENABLED = true;
#elif defined(TWL_CONTRACT_LEVEL_OPT)
inline constexpr bool k_CONTRACT_SAFE_ENABLED    = false;
inline constexpr bool k_CONTRACT_DEFAULT_ENABLED = false;
#else
inline constexpr bool k_CONTRACT_SAFE_ENABLED    = false;
inline constexpr bool k_CONTRACT_DEFAULT_ENABLED = true;
#endif
inline constexpr bool k_CONTRACT_OPT_ENABLED = true;

struct ContractUtil {
    /// Report the specified `violation` to the installed handler. If the
    /// handler returns, abort the process.
    [[gnu::cold]] static void fail(const ContractViolation& violation);

    /// Install the specified `handler` and return the previous one.
    static ContractHandler setHandler(ContractHandler handler) noexcept;

    /// Return the installed handler.
    static ContractHandler handler() noexcept;

    /// Write the specified `violation` to stderr and abort.
    [[noreturn]] static void abortHandler(const ContractViolation& violation);
};

} // namespace twl

#define TWL_CONTRACT_CHECK_(LEVEL, X)                                                              \
    do {                                                                                           \
        if (!(X)) [[unlikely]] {                                                                   \
            ::twl::ContractUtil::fail(::twl::ContractViolation{#X, __FILE__, __LINE__, LEVEL});    \
        }                                                                                          \
    } while (false)

#define TWL_CONTRACT_IGNORE_(X) static_cast<void>(sizeof((X) ? 1 : 0))

#if defined(TWL_CONTRACT_LEVEL_SAFE)
#define TWL_ASSERT_SAFE(X) TWL_CONTRACT_CHECK_(::twl::ContractLevel::e_SAFE, X)
#else
#define TWL_ASSERT_SAFE(X) TWL_CONTRACT_IGNORE_(X)
#endif

#if defined(TWL_CONTRACT_LEVEL_OPT)
#define TWL_ASSERT(X) TWL_CONTRACT_IGNORE_(X)
#else
#define TWL_ASSERT(X) TWL_CONTRACT_CHECK_(::twl::ContractLevel::e_DEFAULT, X)
#endif

#define TWL_ASSERT_OPT(X) TWL_CONTRACT_CHECK_(::twl::ContractLevel::e_OPT, X)

#endif
