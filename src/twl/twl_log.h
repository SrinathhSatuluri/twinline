// twl_log.h                                                        -*-C++-*-
#ifndef INCLUDED_TWL_LOG
#define INCLUDED_TWL_LOG

//@PURPOSE: Provide allocation-free logging with an observer hook.
//
//@CLASSES:
//  twl::Severity:    record severity
//  twl::LogRecord:   one record, valid only during 'LogObserver::publish'
//  twl::LogObserver: protocol for receiving records
//  twl::Log:         namespace for writing records and installing observers
//
//@MACROS:
//  TWL_LOG_DEBUG, TWL_LOG_INFO, TWL_LOG_WARN, TWL_LOG_ERROR
//
//@DESCRIPTION: Records are formatted into a fixed stack buffer (long
// messages are truncated), so writing a record never allocates. With no
// observer installed, records at or above the threshold go to stderr.
//
// Tests install an observer ('twltst::ScopedLogObserver') to assert that a
// record was written: the BlazingMQ 'bmqtst::ScopedLogObserver' paradigm.
// TwinLine's "fail loudly" rule is tested this way: every declared gap,
// timeout and malformed packet must produce a record.
//
// Milestone 0 logs synchronously. An asynchronous, off-hot-path logger
// replaces the stderr sink before the handler goes on the hot path.

#include <string_view>

namespace twl {

enum class Severity : unsigned char { e_DEBUG, e_INFO, e_WARN, e_ERROR };

const char* toAscii(Severity severity) noexcept;

struct LogRecord {
    Severity         d_severity;
    std::string_view d_category;
    std::string_view d_message;
    const char*      d_file;
    int              d_line;
};

class LogObserver {
  public:
    virtual ~LogObserver();

    /// Receive the specified `record`. Called on the writing thread; the
    /// record's views are valid only for the duration of the call.
    virtual void publish(const LogRecord& record) = 0;
};

struct Log {
    static constexpr int k_MAX_MESSAGE = 512;

    /// Install the specified `observer` (null restores the stderr sink) and
    /// return the previous one. The caller keeps ownership.
    static LogObserver* setObserver(LogObserver* observer) noexcept;

    /// Records below the specified `threshold` are discarded. The default
    /// threshold is 'e_INFO'.
    static void setThreshold(Severity threshold) noexcept;

    [[nodiscard]] static Severity threshold() noexcept;

    [[nodiscard]] static bool isEnabled(Severity severity) noexcept;

    [[gnu::format(printf, 5, 6)]] static void write(Severity severity, std::string_view category,
                                                    const char* file, int line, const char* format,
                                                    ...) noexcept;
};

} // namespace twl

#define TWL_LOG_(SEVERITY, CATEGORY, ...)                                                          \
    do {                                                                                           \
        if (::twl::Log::isEnabled(SEVERITY)) {                                                     \
            ::twl::Log::write(SEVERITY, CATEGORY, __FILE__, __LINE__, __VA_ARGS__);                \
        }                                                                                          \
    } while (false)

#define TWL_LOG_DEBUG(CATEGORY, ...) TWL_LOG_(::twl::Severity::e_DEBUG, CATEGORY, __VA_ARGS__)
#define TWL_LOG_INFO(CATEGORY, ...) TWL_LOG_(::twl::Severity::e_INFO, CATEGORY, __VA_ARGS__)
#define TWL_LOG_WARN(CATEGORY, ...) TWL_LOG_(::twl::Severity::e_WARN, CATEGORY, __VA_ARGS__)
#define TWL_LOG_ERROR(CATEGORY, ...) TWL_LOG_(::twl::Severity::e_ERROR, CATEGORY, __VA_ARGS__)

#endif
