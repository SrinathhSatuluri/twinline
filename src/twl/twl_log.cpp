// twl_log.cpp                                                      -*-C++-*-
#include <twl_log.h>

#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstdio>

namespace twl {
namespace {

// Process-wide by design: one log for the process.
// NOLINTBEGIN(cppcoreguidelines-avoid-non-const-global-variables)
std::atomic<LogObserver*> g_observer{nullptr};
std::atomic<int>          g_threshold{static_cast<int>(Severity::e_INFO)};
// NOLINTEND(cppcoreguidelines-avoid-non-const-global-variables)

} // namespace

const char* toAscii(Severity severity) noexcept
{
    switch (severity) {
    case Severity::e_DEBUG: return "DEBUG";
    case Severity::e_INFO: return "INFO";
    case Severity::e_WARN: return "WARN";
    case Severity::e_ERROR: return "ERROR";
    }
    return "(* UNKNOWN *)";
}

LogObserver::~LogObserver() = default;

LogObserver* Log::setObserver(LogObserver* observer) noexcept
{
    return g_observer.exchange(observer, std::memory_order_acq_rel);
}

void Log::setThreshold(Severity threshold) noexcept
{
    g_threshold.store(static_cast<int>(threshold), std::memory_order_relaxed);
}

Severity Log::threshold() noexcept
{
    return static_cast<Severity>(g_threshold.load(std::memory_order_relaxed));
}

bool Log::isEnabled(Severity severity) noexcept
{
    return static_cast<int>(severity) >= g_threshold.load(std::memory_order_relaxed);
}

void Log::write(Severity severity, std::string_view category, const char* file, int line,
                const char* format, ...) noexcept
{
    char    buffer[k_MAX_MESSAGE];
    va_list args;
    va_start(args, format);
    const int written = std::vsnprintf(buffer, sizeof buffer, format, args);
    va_end(args);
    const auto length = static_cast<std::size_t>(std::clamp(written, 0, k_MAX_MESSAGE - 1));

    const LogRecord record{severity, category, std::string_view(buffer, length), file, line};

    if (LogObserver* observer = g_observer.load(std::memory_order_acquire)) {
        observer->publish(record);
        return;
    }
    std::fprintf(stderr, "%-5s %.*s %s:%d %.*s\n", toAscii(severity),
                 static_cast<int>(category.size()), category.data(), file, line,
                 static_cast<int>(record.d_message.size()), record.d_message.data());
}

} // namespace twl
