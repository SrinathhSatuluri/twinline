// twltst_testguard.cpp                                             -*-C++-*-
#include <twltst_testguard.h>

#include <twl_contract.h>

#include <cstdlib>
#include <new>
#include <stdexcept>
#include <string>

// ----------------------------------------------------------------------------
// Global operator new/delete replacement: count per-thread allocations and
// forward to malloc/free. Defined in this translation unit so they are linked
// whenever TestGuard is. malloc/free are the point here, so the no-malloc
// check is off for this section.
// ----------------------------------------------------------------------------

// NOLINTBEGIN(cppcoreguidelines-no-malloc)
namespace {

// Per-thread by design: counts only the test's own thread.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
thread_local std::uint64_t t_globalAllocations = 0;

} // namespace

#if TWLTST_GLOBAL_ALLOCATION_COUNTING

namespace {

void* allocateOrNull(std::size_t size, std::size_t alignment) noexcept
{
    ++t_globalAllocations;
    if (size == 0) {
        size = 1;
    }
    if (alignment <= alignof(std::max_align_t)) {
        return std::malloc(size);
    }
    const std::size_t rounded = (size + alignment - 1) / alignment * alignment;
    return std::aligned_alloc(alignment, rounded);
}

void* allocateOrThrow(std::size_t size, std::size_t alignment)
{
    void* p = allocateOrNull(size, alignment);
    if (p == nullptr) {
        throw std::bad_alloc();
    }
    return p;
}

constexpr std::size_t k_DEFAULT_ALIGN = alignof(std::max_align_t);

} // namespace

// NOLINTBEGIN(misc-new-delete-overloads)
void* operator new(std::size_t size)
{
    return allocateOrThrow(size, k_DEFAULT_ALIGN);
}
void* operator new[](std::size_t size)
{
    return allocateOrThrow(size, k_DEFAULT_ALIGN);
}
void* operator new(std::size_t size, std::align_val_t alignment)
{
    return allocateOrThrow(size, static_cast<std::size_t>(alignment));
}
void* operator new[](std::size_t size, std::align_val_t alignment)
{
    return allocateOrThrow(size, static_cast<std::size_t>(alignment));
}
void* operator new(std::size_t size, const std::nothrow_t&) noexcept
{
    return allocateOrNull(size, k_DEFAULT_ALIGN);
}
void* operator new[](std::size_t size, const std::nothrow_t&) noexcept
{
    return allocateOrNull(size, k_DEFAULT_ALIGN);
}
void* operator new(std::size_t size, std::align_val_t alignment, const std::nothrow_t&) noexcept
{
    return allocateOrNull(size, static_cast<std::size_t>(alignment));
}
void* operator new[](std::size_t size, std::align_val_t alignment, const std::nothrow_t&) noexcept
{
    return allocateOrNull(size, static_cast<std::size_t>(alignment));
}

void operator delete(void* p) noexcept
{
    std::free(p);
}
void operator delete[](void* p) noexcept
{
    std::free(p);
}
void operator delete(void* p, std::size_t) noexcept
{
    std::free(p);
}
void operator delete[](void* p, std::size_t) noexcept
{
    std::free(p);
}
void operator delete(void* p, std::align_val_t) noexcept
{
    std::free(p);
}
void operator delete[](void* p, std::align_val_t) noexcept
{
    std::free(p);
}
void operator delete(void* p, std::size_t, std::align_val_t) noexcept
{
    std::free(p);
}
void operator delete[](void* p, std::size_t, std::align_val_t) noexcept
{
    std::free(p);
}
void operator delete(void* p, const std::nothrow_t&) noexcept
{
    std::free(p);
}
void operator delete[](void* p, const std::nothrow_t&) noexcept
{
    std::free(p);
}
void operator delete(void* p, std::align_val_t, const std::nothrow_t&) noexcept
{
    std::free(p);
}
void operator delete[](void* p, std::align_val_t, const std::nothrow_t&) noexcept
{
    std::free(p);
}
// NOLINTEND(misc-new-delete-overloads)

#endif // TWLTST_GLOBAL_ALLOCATION_COUNTING
// NOLINTEND(cppcoreguidelines-no-malloc)

namespace twltst {

std::uint64_t threadGlobalAllocations() noexcept
{
    return t_globalAllocations;
}

// ----------------------------------------------------------------------------
// GlobalAllocationScope
// ----------------------------------------------------------------------------

GlobalAllocationScope::GlobalAllocationScope() noexcept
    : d_start(t_globalAllocations)
{
}

std::uint64_t GlobalAllocationScope::allocations() const noexcept
{
    return t_globalAllocations - d_start;
}

// ----------------------------------------------------------------------------
// TestGuard
// ----------------------------------------------------------------------------

TestGuard::TestGuard()
    : d_previousDefault(std::pmr::set_default_resource(&d_defaultResource))
    , d_previousHandler(twl::ContractUtil::setHandler(&failingContractHandler))
{
}

TestGuard::~TestGuard()
{
    twl::ContractUtil::setHandler(d_previousHandler);
    std::pmr::set_default_resource(d_previousDefault);
}

std::pmr::memory_resource* TestGuard::resource() noexcept
{
    return &d_testResource;
}

CountingResource& TestGuard::testResource() noexcept
{
    return d_testResource;
}

CountingResource& TestGuard::defaultResource() noexcept
{
    return d_defaultResource;
}

void TestGuard::disableDefaultResourceCheck() noexcept
{
    d_checkDefault = false;
}

void TestGuard::disableGlobalAllocationCheck() noexcept
{
    d_checkGlobal = false;
}

void TestGuard::finish()
{
    if (d_finished) {
        return;
    }
    d_finished = true;

    // Read every counter before reporting: reporting itself allocates.
    const std::uint64_t globalAllocations = d_globalScope.allocations();
    const std::uint64_t leakedBlocks      = d_testResource.numBlocksInUse();
    const std::uint64_t leakedBytes       = d_testResource.numBytesInUse();
    const std::uint64_t mismatches        = d_testResource.numMismatches();
    const std::uint64_t defaultUses       = d_defaultResource.numAllocations();

    if (leakedBlocks != 0) {
        ADD_FAILURE() << "memory leak: " << leakedBlocks << " block(s), " << leakedBytes
                      << " byte(s) still in use in the test resource";
    }
    if (mismatches != 0) {
        ADD_FAILURE() << mismatches << " deallocation(s) with the wrong size or alignment";
    }
    if (d_checkDefault && defaultUses != 0) {
        ADD_FAILURE() << "default resource used " << defaultUses
                      << " time(s): pass the test resource explicitly";
    }
    if (d_checkGlobal && globalAllocations != 0) {
        ADD_FAILURE() << "global operator new called " << globalAllocations
                      << " time(s) on the test thread";
    }
}

void TestGuard::failingContractHandler(const twl::ContractViolation& violation)
{
    ADD_FAILURE_AT(violation.d_file, violation.d_line)
        << "unexpected contract violation (" << twl::toAscii(violation.d_level)
        << " level): " << violation.d_expression;
    throw std::logic_error(std::string("contract violation: ") + violation.d_expression);
}

// ----------------------------------------------------------------------------
// GuardedTest
// ----------------------------------------------------------------------------

namespace {

TestGuard& checked(std::optional<TestGuard>& guard)
{
    if (!guard.has_value()) {
        std::abort(); // used outside SetUp/TearDown: a bug in the test
    }
    return *guard;
}

} // namespace

void GuardedTest::SetUp()
{
    d_guard.emplace();
}

void GuardedTest::TearDown()
{
    checked(d_guard).finish();
    d_guard.reset();
}

TestGuard& GuardedTest::guard()
{
    return checked(d_guard);
}

std::pmr::memory_resource* GuardedTest::resource()
{
    return checked(d_guard).resource();
}

} // namespace twltst
