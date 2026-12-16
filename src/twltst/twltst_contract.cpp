// twltst_contract.cpp                                              -*-C++-*-
#include <twltst_contract.h>

namespace twltst {
namespace {

void throwingHandler(const twl::ContractViolation& violation)
{
    throw ContractFailure{violation};
}

} // namespace

ScopedThrowingContractHandler::ScopedThrowingContractHandler() noexcept
    : d_previous(twl::ContractUtil::setHandler(&throwingHandler))
{
}

ScopedThrowingContractHandler::~ScopedThrowingContractHandler()
{
    twl::ContractUtil::setHandler(d_previous);
}

} // namespace twltst
