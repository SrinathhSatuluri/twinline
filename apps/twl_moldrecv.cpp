// twl_moldrecv.cpp                                                 -*-C++-*-
//
// Receive MoldUDP64 packets on a UDP socket, validate each one, track
// sequence gaps, and print a JSON summary when the session ends or a timeout
// expires. Milestone 0's real binary for the integration-test harness: it
// exercises the parser, the clock and the logging paths end to end.
//
// Usage: twl_moldrecv [--bind ADDR] [--port N] [--timeout-ms N]
//
// Prints "LISTENING port=<n>" once ready (port 0 picks a free one), then
// "SUMMARY {...}" before exiting. Exit status: 0 after an end-of-session
// packet, 3 on timeout, 2 on a usage or socket error.

#include <twl_clock.h>
#include <twl_log.h>
#include <twl_moldparser.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <string_view>

namespace {

constexpr std::string_view k_CATEGORY = "moldrecv";

/// Thread-safe 'strerror' (the GNU 'strerror_r', which returns the text).
const char* errorText(int error, std::array<char, 128>& buffer) noexcept
{
    return ::strerror_r(error, buffer.data(), buffer.size());
}

struct Options {
    const char*   d_bind    = "127.0.0.1";
    std::uint16_t d_port    = 0;
    twl::Nanos    d_timeout = 5 * twl::k_NANOS_PER_SECOND;
};

struct Stats {
    std::uint64_t d_packets      = 0;
    std::uint64_t d_messages     = 0;
    std::uint64_t d_heartbeats   = 0;
    std::uint64_t d_malformed    = 0;
    std::uint64_t d_gaps         = 0;
    std::uint64_t d_missing      = 0;
    std::uint64_t d_duplicates   = 0;
    std::uint64_t d_nextSequence = 0;
    bool          d_endOfSession = false;
};

std::optional<Options> parseOptions(int argc, char** argv)
{
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        if (i + 1 >= argc) {
            return std::nullopt;
        }
        const char* value = argv[++i];
        if (arg == "--bind") {
            options.d_bind = value;
        }
        else if (arg == "--port") {
            options.d_port = static_cast<std::uint16_t>(std::strtoul(value, nullptr, 10));
        }
        else if (arg == "--timeout-ms") {
            options.d_timeout =
                static_cast<twl::Nanos>(std::strtoll(value, nullptr, 10)) * twl::k_NANOS_PER_MILLI;
        }
        else {
            return std::nullopt;
        }
    }
    return options;
}

void onPacket(Stats& stats, std::span<const std::byte> bytes)
{
    ++stats.d_packets;
    twl::MoldPacketView        view;
    const twl::MoldParseStatus status = view.parse(bytes);
    if (status != twl::MoldParseStatus::e_OK) {
        ++stats.d_malformed;
        TWL_LOG_WARN(k_CATEGORY, "malformed packet of %zu bytes: %s", bytes.size(),
                     twl::toAscii(status));
        return;
    }

    const std::uint64_t first = view.header().d_sequenceNumber;
    if (stats.d_nextSequence == 0) {
        stats.d_nextSequence = first; // first packet of the session
    }
    if (first > stats.d_nextSequence) {
        ++stats.d_gaps;
        stats.d_missing += first - stats.d_nextSequence;
        TWL_LOG_WARN(k_CATEGORY,
                     "gap: expected sequence %" PRIu64 ", got %" PRIu64 " (%" PRIu64 " missing)",
                     stats.d_nextSequence, first, first - stats.d_nextSequence);
    }
    else if (first < stats.d_nextSequence && view.messageCount() != 0) {
        ++stats.d_duplicates;
        TWL_LOG_INFO(k_CATEGORY, "duplicate or late packet at sequence %" PRIu64, first);
    }

    switch (view.kind()) {
    case twl::MoldPacketKind::e_HEARTBEAT: ++stats.d_heartbeats; break;
    case twl::MoldPacketKind::e_END_OF_SESSION: stats.d_endOfSession = true; break;
    case twl::MoldPacketKind::e_DATA: stats.d_messages += view.messageCount(); break;
    }
    if (view.nextSequenceNumber() > stats.d_nextSequence) {
        stats.d_nextSequence = view.nextSequenceNumber();
    }
}

void printSummary(const Stats& stats)
{
    std::printf("SUMMARY {\"packets\": %" PRIu64 ", \"messages\": %" PRIu64
                ", \"heartbeats\": %" PRIu64 ", \"malformed\": %" PRIu64 ", \"gaps\": %" PRIu64
                ", \"missing\": %" PRIu64 ", \"duplicates\": %" PRIu64
                ", \"next_sequence\": %" PRIu64 ", \"end_of_session\": %s}\n",
                stats.d_packets, stats.d_messages, stats.d_heartbeats, stats.d_malformed,
                stats.d_gaps, stats.d_missing, stats.d_duplicates, stats.d_nextSequence,
                stats.d_endOfSession ? "true" : "false");
    std::fflush(stdout);
}

} // namespace

int main(int argc, char** argv)
{
    std::array<char, 128>        errorBuffer{};
    const std::optional<Options> options = parseOptions(argc, argv);
    if (!options) {
        std::fprintf(stderr, "usage: %s [--bind ADDR] [--port N] [--timeout-ms N]\n", argv[0]);
        return 2;
    }

    const int fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        TWL_LOG_ERROR(k_CATEGORY, "socket: %s", errorText(errno, errorBuffer));
        return 2;
    }
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port   = htons(options->d_port);
    if (::inet_pton(AF_INET, options->d_bind, &address.sin_addr) != 1 ||
        ::bind(fd, reinterpret_cast<const sockaddr*>(&address), sizeof address) != 0) {
        TWL_LOG_ERROR(k_CATEGORY, "bind %s:%u: %s", options->d_bind,
                      static_cast<unsigned>(options->d_port), errorText(errno, errorBuffer));
        ::close(fd);
        return 2;
    }
    socklen_t length = sizeof address;
    ::getsockname(fd, reinterpret_cast<sockaddr*>(&address), &length);
    std::printf("LISTENING port=%u\n", static_cast<unsigned>(ntohs(address.sin_port)));
    std::fflush(stdout);

    const twl::MonotonicClock    clock;
    const twl::Nanos             deadline = clock.now() + options->d_timeout;
    std::array<std::byte, 65536> buffer{};
    Stats                        stats;

    while (!stats.d_endOfSession) {
        const twl::Nanos remaining = deadline - clock.now();
        if (remaining <= 0) {
            break;
        }
        pollfd    pfd{fd, POLLIN, 0};
        const int ready = ::poll(&pfd, 1, static_cast<int>(remaining / twl::k_NANOS_PER_MILLI) + 1);
        if (ready < 0 && errno != EINTR) {
            TWL_LOG_ERROR(k_CATEGORY, "poll: %s", errorText(errno, errorBuffer));
            break;
        }
        if (ready <= 0) {
            continue;
        }
        const ssize_t received = ::recv(fd, buffer.data(), buffer.size(), 0);
        if (received < 0) {
            TWL_LOG_ERROR(k_CATEGORY, "recv: %s", errorText(errno, errorBuffer));
            continue;
        }
        onPacket(stats,
                 std::span<const std::byte>(buffer.data(), static_cast<std::size_t>(received)));
    }

    ::close(fd);
    if (!stats.d_endOfSession) {
        TWL_LOG_WARN(k_CATEGORY, "timed out before end of session");
    }
    printSummary(stats);
    return stats.d_endOfSession ? 0 : 3;
}
