// twl_moldparser.cpp                                               -*-C++-*-
#include <twl_moldparser.h>

#include <twl_contract.h>

#include <limits>

namespace twl {
namespace {

template <class UINT> UINT readBigEndian(const std::byte* bytes) noexcept
{
    UINT value = 0;
    for (std::size_t i = 0; i < sizeof(UINT); ++i) {
        value = static_cast<UINT>(static_cast<UINT>(value << 8U) | static_cast<UINT>(bytes[i]));
    }
    return value;
}

} // namespace

const char* toAscii(MoldParseStatus status) noexcept
{
    switch (status) {
    case MoldParseStatus::e_OK: return "OK";
    case MoldParseStatus::e_TRUNCATED_HEADER: return "TRUNCATED_HEADER";
    case MoldParseStatus::e_TRUNCATED_LENGTH: return "TRUNCATED_LENGTH";
    case MoldParseStatus::e_TRUNCATED_MESSAGE: return "TRUNCATED_MESSAGE";
    case MoldParseStatus::e_TRAILING_BYTES: return "TRAILING_BYTES";
    case MoldParseStatus::e_HEARTBEAT_WITH_PAYLOAD: return "HEARTBEAT_WITH_PAYLOAD";
    case MoldParseStatus::e_END_OF_SESSION_WITH_PAYLOAD: return "END_OF_SESSION_WITH_PAYLOAD";
    case MoldParseStatus::e_SEQUENCE_OVERFLOW: return "SEQUENCE_OVERFLOW";
    }
    return "(* UNKNOWN *)";
}

const char* toAscii(MoldPacketKind kind) noexcept
{
    switch (kind) {
    case MoldPacketKind::e_DATA: return "DATA";
    case MoldPacketKind::e_HEARTBEAT: return "HEARTBEAT";
    case MoldPacketKind::e_END_OF_SESSION: return "END_OF_SESSION";
    }
    return "(* UNKNOWN *)";
}

// ----------------------------------------------------------------------------
// MoldPacketView::Iterator
// ----------------------------------------------------------------------------

MoldPacketView::Iterator::Iterator(const std::byte* block) noexcept
    : d_block(block)
{
}

MoldPacketView::Iterator::value_type MoldPacketView::Iterator::operator*() const noexcept
{
    const auto length = readBigEndian<std::uint16_t>(d_block);
    return {d_block + k_LENGTH_SIZE, length};
}

MoldPacketView::Iterator& MoldPacketView::Iterator::operator++() noexcept
{
    d_block += k_LENGTH_SIZE + readBigEndian<std::uint16_t>(d_block);
    return *this;
}

MoldPacketView::Iterator MoldPacketView::Iterator::operator++(int) noexcept
{
    Iterator previous = *this;
    ++*this;
    return previous;
}

// ----------------------------------------------------------------------------
// MoldPacketView
// ----------------------------------------------------------------------------

MoldParseStatus MoldPacketView::parse(std::span<const std::byte> packet) noexcept
{
    d_valid  = false;
    d_packet = {};

    if (packet.size() < k_HEADER_SIZE) {
        return MoldParseStatus::e_TRUNCATED_HEADER;
    }
    MoldHeader header;
    for (std::size_t i = 0; i < header.d_session.size(); ++i) {
        header.d_session[i] = static_cast<char>(packet[i]);
    }
    header.d_sequenceNumber = readBigEndian<std::uint64_t>(packet.data() + 10);
    header.d_messageCount   = readBigEndian<std::uint16_t>(packet.data() + 18);

    const std::span<const std::byte> blocks = packet.subspan(k_HEADER_SIZE);
    if (header.d_messageCount == k_HEARTBEAT_COUNT) {
        if (!blocks.empty()) {
            return MoldParseStatus::e_HEARTBEAT_WITH_PAYLOAD;
        }
    }
    else if (header.d_messageCount == k_END_OF_SESSION_COUNT) {
        if (!blocks.empty()) {
            return MoldParseStatus::e_END_OF_SESSION_WITH_PAYLOAD;
        }
    }
    else {
        if (header.d_sequenceNumber >
            std::numeric_limits<std::uint64_t>::max() - header.d_messageCount) {
            return MoldParseStatus::e_SEQUENCE_OVERFLOW;
        }
        std::size_t offset = 0;
        for (std::uint16_t i = 0; i < header.d_messageCount; ++i) {
            if (blocks.size() - offset < k_LENGTH_SIZE) {
                return MoldParseStatus::e_TRUNCATED_LENGTH;
            }
            const std::size_t length = readBigEndian<std::uint16_t>(blocks.data() + offset);
            offset += k_LENGTH_SIZE;
            if (blocks.size() - offset < length) {
                return MoldParseStatus::e_TRUNCATED_MESSAGE;
            }
            offset += length;
        }
        if (offset != blocks.size()) {
            return MoldParseStatus::e_TRAILING_BYTES;
        }
    }

    d_header = header;
    d_packet = packet;
    d_valid  = true;
    return MoldParseStatus::e_OK;
}

bool MoldPacketView::isValid() const noexcept
{
    return d_valid;
}

const MoldHeader& MoldPacketView::header() const
{
    TWL_ASSERT(d_valid);
    return d_header;
}

MoldPacketKind MoldPacketView::kind() const
{
    TWL_ASSERT(d_valid);
    switch (d_header.d_messageCount) {
    case k_HEARTBEAT_COUNT: return MoldPacketKind::e_HEARTBEAT;
    case k_END_OF_SESSION_COUNT: return MoldPacketKind::e_END_OF_SESSION;
    default: return MoldPacketKind::e_DATA;
    }
}

std::size_t MoldPacketView::messageCount() const
{
    return kind() == MoldPacketKind::e_DATA ? d_header.d_messageCount : 0U;
}

std::uint64_t MoldPacketView::sequenceOf(std::size_t index) const
{
    TWL_ASSERT_SAFE(index < messageCount());
    return d_header.d_sequenceNumber + index;
}

std::uint64_t MoldPacketView::nextSequenceNumber() const
{
    return d_header.d_sequenceNumber + messageCount();
}

MoldPacketView::Iterator MoldPacketView::begin() const
{
    TWL_ASSERT(d_valid);
    if (kind() != MoldPacketKind::e_DATA) {
        return end();
    }
    return Iterator(d_packet.data() + k_HEADER_SIZE);
}

MoldPacketView::Iterator MoldPacketView::end() const
{
    TWL_ASSERT(d_valid);
    return Iterator(d_packet.data() + d_packet.size());
}

} // namespace twl
