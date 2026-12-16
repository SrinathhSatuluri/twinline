// twl_moldparser.fuzz.cpp                                          -*-C++-*-
//
// libFuzzer target for 'twl::MoldPacketView'. Any input must parse without
// undefined behaviour; a packet that parses must satisfy the invariants
// below. Built with -fsanitize=fuzzer in the fuzz preset, and as a corpus
// replayer (replay_main.cpp) in every other preset so the seeds run as a
// regression test everywhere.

#include <twl_moldparser.h>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <span>

namespace {

void require(bool condition)
{
    if (!condition) {
        std::abort();
    }
}

} // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    const std::span<const std::byte> bytes(reinterpret_cast<const std::byte*>(data), size);

    twl::MoldPacketView view;
    if (view.parse(bytes) != twl::MoldParseStatus::e_OK) {
        require(!view.isValid());
        return 0;
    }
    require(view.isValid());
    require(size >= twl::MoldPacketView::k_HEADER_SIZE);

    // The blocks account for every byte after the header, and their number
    // matches the header's count.
    std::size_t consumed = twl::MoldPacketView::k_HEADER_SIZE;
    std::size_t count    = 0;
    for (std::span<const std::byte> const payload : view) {
        consumed += twl::MoldPacketView::k_LENGTH_SIZE + payload.size();
        ++count;
    }
    require(consumed == size);
    require(count == view.messageCount());
    // The sequence range never wraps past 2^64 - 1.
    require(view.header().d_sequenceNumber <=
            std::numeric_limits<std::uint64_t>::max() - view.messageCount());
    require(view.nextSequenceNumber() == view.header().d_sequenceNumber + view.messageCount());
    if (view.kind() != twl::MoldPacketKind::e_DATA) {
        require(size == twl::MoldPacketView::k_HEADER_SIZE);
    }
    return 0;
}
