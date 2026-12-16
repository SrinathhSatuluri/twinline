// twl_contract.cpp                                                 -*-C++-*-
#include <twl_contract.h>

#include <atomic>
#include <cstdio>
#include <cstdlib>

namespace twl {
namespace {

// Process-wide by design, like BDE's assertion handler.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
std::atomic<ContractHandler> g_handler{&ContractUtil::abortHandler};

} // namespace

const char* toAscii(ContractLevel level) noexcept
{
    switch (level) {
    case ContractLevel::e_OPT: return "OPT";
    case ContractLevel::e_DEFAULT: return "DEFAULT";
    case ContractLevel::e_SAFE: return "SAFE";
    }
    return "(* UNKNOWN *)";
}

void ContractUtil::fail(const ContractViolation& violation)
{
    g_handler.load(std::memory_order_acquire)(violation);
    // A handler that returns would let execution continue past a broken
    // precondition. Never allow that.
    std::abort();
}

ContractHandler ContractUtil::setHandler(ContractHandler handler) noexcept
{
    return g_handler.exchange(handler ? handler : &abortHandler, std::memory_order_acq_rel);
}

ContractHandler ContractUtil::handler() noexcept
{
    return g_handler.load(std::memory_order_acquire);
}

void ContractUtil::abortHandler(const ContractViolation& violation)
{
    std::fprintf(stderr, "FATAL %s:%d: contract violation (%s level): %s\n", violation.d_file,
                 violation.d_line, toAscii(violation.d_level), violation.d_expression);
    std::fflush(stderr);
    std::abort();
}

} // namespace twl
