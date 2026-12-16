// twl_moldparser.t.cpp                                             -*-C++-*-
#include <twl_moldparser.h>

#include <twltst_contract.h>
#include <twltst_testguard.h>

#include <gtest/gtest.h>

#include <array>
#include <cstring>
#include <initializer_list>
#include <limits>
#include <string_view>

// ============================================================================
//                                  TEST PLAN
// ----------------------------------------------------------------------------
// [1] Breathing test: a two-message packet parses; header, kind, sequence
//     numbers and payloads are correct.
// [2] Heartbeat and end-of-session packets parse and carry no messages.
// [3] Each malformed shape is rejected with its own status.
// [4] A sequence range that would overflow 64 bits is rejected; the largest
//     range that fits is accepted.
// [5] Zero-length messages are accepted.
// [6] A failed parse leaves the view empty, even after a good one.
// [7] Negative testing: accessors on an empty view and out-of-range
//     'sequenceOf' violate their preconditions.
// [8] Every strict prefix of a valid packet is rejected (run under ASan,
//     this also shows the parser never reads past the end).
// [9] Parsing and iterating never allocate.
// ============================================================================

namespace {

class MoldParserTest : public twltst::GuardedTest {};

/// Builds MoldUDP64 packets in a fixed buffer, so tests don't allocate.
class PacketBuilder {
  public:
    PacketBuilder(std::string_view session, std::uint64_t sequence, std::uint16_t count)
    {
        std::array<char, 10> padded{};
        padded.fill(' ');
        std::memcpy(padded.data(), session.data(), std::min<std::size_t>(session.size(), 10));
        for (char const c : padded) {
            put(static_cast<std::byte>(c));
        }
        putBigEndian(sequence, 8);
        putBigEndian(count, 2);
    }

    PacketBuilder& message(std::string_view payload)
    {
        putBigEndian(payload.size(), 2);
        for (char const c : payload) {
            put(static_cast<std::byte>(c));
        }
        return *this;
    }

    PacketBuilder& raw(std::initializer_list<unsigned> bytes)
    {
        for (unsigned const b : bytes) {
            put(static_cast<std::byte>(b));
        }
        return *this;
    }

    [[nodiscard]] std::span<const std::byte> bytes() const { return {d_buffer.data(), d_size}; }

  private:
    void put(std::byte b) { d_buffer.at(d_size++) = b; }

    void putBigEndian(std::uint64_t value, int width)
    {
        for (int shift = (width - 1) * 8; shift >= 0; shift -= 8) {
            put(static_cast<std::byte>((value >> static_cast<unsigned>(shift)) & 0xFFU));
        }
    }

    std::array<std::byte, 1500> d_buffer{};
    std::size_t                 d_size = 0;
};

bool payloadEquals(std::span<const std::byte> payload, std::string_view expected)
{
    return payload.size() == expected.size() &&
           std::memcmp(payload.data(), expected.data(), expected.size()) == 0;
}

TEST_F(MoldParserTest, Case1Breathing)
{
    PacketBuilder packet("SESSION001", 1000, 2);
    packet.message("hello").message("ITCH!");

    twl::MoldPacketView view;
    ASSERT_EQ(view.parse(packet.bytes()), twl::MoldParseStatus::e_OK);
    ASSERT_TRUE(view.isValid());
    EXPECT_EQ(std::string_view(view.header().d_session.data(), 10), "SESSION001");
    EXPECT_EQ(view.header().d_sequenceNumber, 1000U);
    EXPECT_EQ(view.header().d_messageCount, 2U);
    EXPECT_EQ(view.kind(), twl::MoldPacketKind::e_DATA);
    EXPECT_EQ(view.messageCount(), 2U);
    EXPECT_EQ(view.sequenceOf(0), 1000U);
    EXPECT_EQ(view.sequenceOf(1), 1001U);
    EXPECT_EQ(view.nextSequenceNumber(), 1002U);

    auto it = view.begin();
    ASSERT_NE(it, view.end());
    EXPECT_TRUE(payloadEquals(*it, "hello"));
    ++it;
    ASSERT_NE(it, view.end());
    EXPECT_TRUE(payloadEquals(*it, "ITCH!"));
    ++it;
    EXPECT_EQ(it, view.end());
}

TEST_F(MoldParserTest, Case2HeartbeatAndEndOfSession)
{
    twl::MoldPacketView view;

    const PacketBuilder heartbeat("SESSION001", 77, 0);
    ASSERT_EQ(view.parse(heartbeat.bytes()), twl::MoldParseStatus::e_OK);
    EXPECT_EQ(view.kind(), twl::MoldPacketKind::e_HEARTBEAT);
    EXPECT_EQ(view.messageCount(), 0U);
    EXPECT_EQ(view.nextSequenceNumber(), 77U);
    EXPECT_EQ(view.begin(), view.end());

    const PacketBuilder endOfSession("SESSION001", 78, 0xFFFF);
    ASSERT_EQ(view.parse(endOfSession.bytes()), twl::MoldParseStatus::e_OK);
    EXPECT_EQ(view.kind(), twl::MoldPacketKind::e_END_OF_SESSION);
    EXPECT_EQ(view.messageCount(), 0U);
    EXPECT_EQ(view.begin(), view.end());
}

TEST_F(MoldParserTest, Case3MalformedPackets)
{
    using Status = twl::MoldParseStatus;
    struct Row {
        int           d_line = 0;
        PacketBuilder d_packet;
        std::size_t   d_truncateTo = 0; // 0: use the whole packet
        Status        d_expected   = Status::e_OK;
    };
    const Row rows[] = {
        {__LINE__, PacketBuilder("S", 1, 1), 19, Status::e_TRUNCATED_HEADER},
        {__LINE__, PacketBuilder("S", 1, 1), 0, Status::e_TRUNCATED_LENGTH},
        {__LINE__, PacketBuilder("S", 1, 1).raw({0x00}), 0, Status::e_TRUNCATED_LENGTH},
        {__LINE__, PacketBuilder("S", 1, 1).raw({0x00, 0x05, 'a'}), 0, Status::e_TRUNCATED_MESSAGE},
        {__LINE__, PacketBuilder("S", 1, 2).message("a"), 0, Status::e_TRUNCATED_LENGTH},
        {__LINE__, PacketBuilder("S", 1, 1).message("a").raw({0x00}), 0, Status::e_TRAILING_BYTES},
        {__LINE__, PacketBuilder("S", 1, 0).raw({0x00}), 0, Status::e_HEARTBEAT_WITH_PAYLOAD},
        {__LINE__, PacketBuilder("S", 1, 0xFFFF).raw({0x00}), 0,
         Status::e_END_OF_SESSION_WITH_PAYLOAD},
    };
    for (const Row& row : rows) {
        std::span<const std::byte> bytes = row.d_packet.bytes();
        if (row.d_truncateTo != 0) {
            bytes = bytes.first(row.d_truncateTo);
        }
        twl::MoldPacketView view;
        EXPECT_EQ(view.parse(bytes), row.d_expected)
            << "row at line " << row.d_line << " gave " << twl::toAscii(view.parse(bytes));
        EXPECT_FALSE(view.isValid()) << "row at line " << row.d_line;
    }
}

TEST_F(MoldParserTest, Case4SequenceOverflow)
{
    constexpr std::uint64_t k_MAX = std::numeric_limits<std::uint64_t>::max();
    twl::MoldPacketView     view;

    PacketBuilder fits("S", k_MAX - 2, 2);
    fits.message("a").message("b");
    ASSERT_EQ(view.parse(fits.bytes()), twl::MoldParseStatus::e_OK);
    EXPECT_EQ(view.nextSequenceNumber(), k_MAX);

    PacketBuilder overflows("S", k_MAX - 1, 2);
    overflows.message("a").message("b");
    EXPECT_EQ(view.parse(overflows.bytes()), twl::MoldParseStatus::e_SEQUENCE_OVERFLOW);
}

TEST_F(MoldParserTest, Case5ZeroLengthMessages)
{
    PacketBuilder packet("S", 5, 3);
    packet.message("").message("x").message("");
    twl::MoldPacketView view;
    ASSERT_EQ(view.parse(packet.bytes()), twl::MoldParseStatus::e_OK);
    std::size_t total = 0;
    std::size_t count = 0;
    for (std::span<const std::byte> const payload : view) {
        total += payload.size();
        ++count;
    }
    EXPECT_EQ(count, 3U);
    EXPECT_EQ(total, 1U);
}

TEST_F(MoldParserTest, Case6FailedParseEmptiesTheView)
{
    PacketBuilder good("S", 1, 1);
    good.message("a");
    twl::MoldPacketView view;
    ASSERT_EQ(view.parse(good.bytes()), twl::MoldParseStatus::e_OK);
    ASSERT_NE(view.parse(good.bytes().first(5)), twl::MoldParseStatus::e_OK);
    EXPECT_FALSE(view.isValid());
}

TEST_F(MoldParserTest, Case7NegativeTesting)
{
    const twl::MoldPacketView empty;
    TWLTST_EXPECT_CONTRACT_FAIL(DEFAULT, empty.header());
    TWLTST_EXPECT_CONTRACT_FAIL(DEFAULT, empty.kind());
    TWLTST_EXPECT_CONTRACT_FAIL(DEFAULT, empty.begin());

    PacketBuilder packet("S", 10, 2);
    packet.message("a").message("b");
    twl::MoldPacketView view;
    ASSERT_EQ(view.parse(packet.bytes()), twl::MoldParseStatus::e_OK);
    TWLTST_EXPECT_CONTRACT_PASS(SAFE, view.sequenceOf(1));
    TWLTST_EXPECT_CONTRACT_FAIL(SAFE, view.sequenceOf(2));
}

TEST_F(MoldParserTest, Case8EveryStrictPrefixIsRejected)
{
    PacketBuilder packet("SESSION001", 42, 3);
    packet.message("first").message("").message("third message");
    const std::span<const std::byte> full = packet.bytes();

    twl::MoldPacketView view;
    ASSERT_EQ(view.parse(full), twl::MoldParseStatus::e_OK);
    for (std::size_t length = 0; length < full.size(); ++length) {
        EXPECT_NE(view.parse(full.first(length)), twl::MoldParseStatus::e_OK)
            << "prefix of length " << length;
    }
}

TEST_F(MoldParserTest, Case9NoAllocation)
{
    PacketBuilder packet("S", 1, 2);
    packet.message("abc").message("defg");

    const twltst::GlobalAllocationScope scope;
    twl::MoldPacketView                 view;
    std::size_t                         bytes = 0;
    if (view.parse(packet.bytes()) == twl::MoldParseStatus::e_OK) {
        for (std::span<const std::byte> const payload : view) {
            bytes += payload.size();
        }
    }
    EXPECT_EQ(bytes, 7U);
    EXPECT_EQ(scope.allocations(), 0U);
}

} // namespace
