// twltst_countingresource.h                                        -*-C++-*-
#ifndef INCLUDED_TWLTST_COUNTINGRESOURCE
#define INCLUDED_TWLTST_COUNTINGRESOURCE

//@PURPOSE: Provide a memory resource that counts and checks its use.
//
//@CLASSES:
//  twltst::CountingResource: 'std::pmr::memory_resource' that tracks blocks
//
//@DESCRIPTION: The test counterpart of BDE's 'bslma::TestAllocator': every
// allocation and deallocation is counted, outstanding bytes are tracked, and
// a deallocation whose size or alignment doesn't match its allocation is
// recorded as a mismatch. Memory comes from 'std::aligned_alloc', never
// from global 'operator new', so using this resource doesn't trip the
// global-allocation check in 'twltst::TestGuard'. Thread-safe.

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory_resource>

namespace twltst {

class CountingResource : public std::pmr::memory_resource {
  public:
    explicit CountingResource(const char* name) noexcept;
    ~CountingResource() override;

    CountingResource(const CountingResource&)            = delete;
    CountingResource& operator=(const CountingResource&) = delete;
    CountingResource(CountingResource&&)                 = delete;
    CountingResource& operator=(CountingResource&&)      = delete;

    [[nodiscard]] const char*   name() const noexcept;
    [[nodiscard]] std::uint64_t numAllocations() const noexcept;
    [[nodiscard]] std::uint64_t numDeallocations() const noexcept;
    [[nodiscard]] std::uint64_t numBlocksInUse() const noexcept;
    [[nodiscard]] std::uint64_t numBytesInUse() const noexcept;
    [[nodiscard]] std::uint64_t numMismatches() const noexcept;

  private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override;
    void  do_deallocate(void* p, std::size_t bytes, std::size_t alignment) override;
    bool  do_is_equal(const std::pmr::memory_resource& other) const noexcept override;

    const char*                d_name;
    std::atomic<std::uint64_t> d_numAllocations{0};
    std::atomic<std::uint64_t> d_numDeallocations{0};
    std::atomic<std::uint64_t> d_numBytesInUse{0};
    std::atomic<std::uint64_t> d_numMismatches{0};
};

} // namespace twltst

#endif
