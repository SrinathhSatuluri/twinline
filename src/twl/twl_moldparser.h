// twl_moldparser.h                                                 -*-C++-*-
#ifndef INCLUDED_TWL_MOLDPARSER
#define INCLUDED_TWL_MOLDPARSER

//@PURPOSE: Provide a validating, non-owning view of a MoldUDP64 packet.
//
//@CLASSES:
//  twl::MoldHeader:      decoded downstream packet header
//  twl::MoldParseStatus: why a packet was rejected
//  twl::MoldPacketKind:  data, heartbeat or end of session
//  twl::MoldPacketView:  validated view over one packet's bytes
//
//@DESCRIPTION: A MoldUDP64 downstream packet (NASDAQ, "MoldUDP64 Protocol
// Specification") is a 20-byte header followed by message blocks:
//..
//  Header:  Session         10 bytes, alphanumeric
//           Sequence Number  8 bytes, big-endian, sequence of the first message
//           Message Count    2 bytes, big-endian
//  Block:   Message Length   2 bytes, big-endian
//           Message Data     'Message Length' bytes
//..
// A message count of 0 is a heartbeat and 0xFFFF marks the end of the
// session; neither carries message blocks.
//
// 'parse' has a wide contract: it accepts any bytes and either validates the
// whole packet or reports why it is malformed. After a successful parse,
// iteration never reads outside the packet. The view does not own the bytes;
// they must outlive it. Parsing never allocates.
//
// Rejected packets: a short header, a truncated length or message, bytes
// left over after the last block, a heartbeat or end-of-session packet that
// carries a payload, and a data packet whose sequence range would overflow
// 64 bits.

#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <span>

namespace twl {

struct MoldHeader {
    std::array<char, 10> d_session{};
    std::uint64_t        d_sequenceNumber = 0;
    std::uint16_t        d_messageCount   = 0;
};

enum class MoldParseStatus : std::uint8_t {
    e_OK,
    e_TRUNCATED_HEADER,
    e_TRUNCATED_LENGTH,
    e_TRUNCATED_MESSAGE,
    e_TRAILING_BYTES,
    e_HEARTBEAT_WITH_PAYLOAD,
    e_END_OF_SESSION_WITH_PAYLOAD,
    e_SEQUENCE_OVERFLOW,
};

const char* toAscii(MoldParseStatus status) noexcept;

enum class MoldPacketKind : std::uint8_t { e_DATA, e_HEARTBEAT, e_END_OF_SESSION };

const char* toAscii(MoldPacketKind kind) noexcept;

class MoldPacketView {
  public:
    static constexpr std::size_t   k_HEADER_SIZE          = 20;
    static constexpr std::size_t   k_LENGTH_SIZE          = 2;
    static constexpr std::uint16_t k_HEARTBEAT_COUNT      = 0;
    static constexpr std::uint16_t k_END_OF_SESSION_COUNT = 0xFFFF;

    /// Forward iterator over the message payloads of a data packet.
    class Iterator {
      public:
        using iterator_category = std::forward_iterator_tag;
        using value_type        = std::span<const std::byte>;
        using difference_type   = std::ptrdiff_t;
        using pointer           = void;
        using reference         = value_type;

        Iterator() noexcept = default;

        [[nodiscard]] value_type operator*() const noexcept;
        Iterator&                operator++() noexcept;
        Iterator                 operator++(int) noexcept;

        friend bool operator==(const Iterator&, const Iterator&) noexcept = default;

      private:
        friend class MoldPacketView;
        explicit Iterator(const std::byte* block) noexcept;

        const std::byte* d_block = nullptr;
    };

    /// Create an empty view; 'isValid()' is false until a parse succeeds.
    MoldPacketView() noexcept = default;

    /// Validate the specified `packet` and, on success, make this view refer
    /// to it. On failure the view becomes empty. Any input is accepted.
    [[nodiscard]] MoldParseStatus parse(std::span<const std::byte> packet) noexcept;

    [[nodiscard]] bool isValid() const noexcept;

    /// The behavior is undefined unless 'isValid()'.
    [[nodiscard]] const MoldHeader& header() const;
    [[nodiscard]] MoldPacketKind    kind() const;

    /// Return the number of messages carried: 0 for heartbeats and end of
    /// session. The behavior is undefined unless 'isValid()'.
    [[nodiscard]] std::size_t messageCount() const;

    /// Return the sequence number of the message at the specified `index`.
    /// The behavior is undefined unless 'isValid()' and
    /// 'index < messageCount()'.
    [[nodiscard]] std::uint64_t sequenceOf(std::size_t index) const;

    /// Return the sequence number the next packet should start at. The
    /// behavior is undefined unless 'isValid()'.
    [[nodiscard]] std::uint64_t nextSequenceNumber() const;

    /// The behavior is undefined unless 'isValid()'.
    [[nodiscard]] Iterator begin() const;
    [[nodiscard]] Iterator end() const;

  private:
    std::span<const std::byte> d_packet;
    MoldHeader                 d_header;
    bool                       d_valid = false;
};

} // namespace twl

#endif
