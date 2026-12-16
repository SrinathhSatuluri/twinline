// twltst_countingresource.cpp                                      -*-C++-*-
#include <twltst_countingresource.h>

#include <cstdlib>
#include <new>

namespace twltst {
namespace {

// Each block is preceded by a header recording what was requested, so a
// deallocation with the wrong size or alignment is detected.
struct BlockHeader {
    std::size_t d_bytes;
    std::size_t d_alignment;
    std::size_t d_offset; // from the start of the raw allocation to the user block
};

constexpr std::size_t roundUp(std::size_t value, std::size_t alignment) noexcept
{
    return (value + alignment - 1) / alignment * alignment;
}

} // namespace

CountingResource::CountingResource(const char* name) noexcept
    : d_name(name)
{
}

CountingResource::~CountingResource() = default;

const char* CountingResource::name() const noexcept
{
    return d_name;
}

std::uint64_t CountingResource::numAllocations() const noexcept
{
    return d_numAllocations.load();
}

std::uint64_t CountingResource::numDeallocations() const noexcept
{
    return d_numDeallocations.load();
}

std::uint64_t CountingResource::numBlocksInUse() const noexcept
{
    return d_numAllocations.load() - d_numDeallocations.load();
}

std::uint64_t CountingResource::numBytesInUse() const noexcept
{
    return d_numBytesInUse.load();
}

std::uint64_t CountingResource::numMismatches() const noexcept
{
    return d_numMismatches.load();
}

void* CountingResource::do_allocate(std::size_t bytes, std::size_t alignment)
{
    const std::size_t align  = alignment < alignof(BlockHeader) ? alignof(BlockHeader) : alignment;
    const std::size_t offset = roundUp(sizeof(BlockHeader), align);
    const std::size_t total  = roundUp(offset + (bytes == 0 ? 1 : bytes), align);
    // Never global operator new: using this resource must not trip the
    // global-allocation check.
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc)
    void* raw = std::aligned_alloc(align, total);
    if (raw == nullptr) {
        throw std::bad_alloc();
    }
    auto* user = static_cast<std::byte*>(raw) + offset;
    auto* hdr  = reinterpret_cast<BlockHeader*>(user - sizeof(BlockHeader));
    *hdr       = BlockHeader{bytes, alignment, offset};
    d_numAllocations.fetch_add(1);
    d_numBytesInUse.fetch_add(bytes);
    return user;
}

void CountingResource::do_deallocate(void* p, std::size_t bytes, std::size_t alignment)
{
    auto*       user = static_cast<std::byte*>(p);
    const auto* hdr  = reinterpret_cast<const BlockHeader*>(user - sizeof(BlockHeader));
    if (hdr->d_bytes != bytes || hdr->d_alignment != alignment) {
        d_numMismatches.fetch_add(1);
    }
    d_numDeallocations.fetch_add(1);
    d_numBytesInUse.fetch_sub(hdr->d_bytes);
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc)
    std::free(user - hdr->d_offset);
}

bool CountingResource::do_is_equal(const std::pmr::memory_resource& other) const noexcept
{
    return this == &other;
}

} // namespace twltst
