// twltst_scopedlogobserver.h                                       -*-C++-*-
#ifndef INCLUDED_TWLTST_SCOPEDLOGOBSERVER
#define INCLUDED_TWLTST_SCOPEDLOGOBSERVER

//@PURPOSE: Provide a scoped observer that captures log records for tests.
//
//@CLASSES:
//  twltst::ScopedLogObserver: installs itself as the 'twl::Log' observer
//
//@DESCRIPTION: The counterpart of BlazingMQ's 'bmqtst::ScopedLogObserver'.
// While alive it captures every record at or above a minimum severity, then
// restores the previous observer. Records are copied into memory from the
// supplied resource (normally the test guard's), so capturing a record
// doesn't count as a global allocation. Thread-safe.
//..
//  twltst::ScopedLogObserver observer(resource());
//  handlePacket(badBytes);
//  EXPECT_EQ(observer.count(twl::Severity::e_WARN), 1U);
//  EXPECT_TRUE(observer.contains("TRUNCATED_HEADER"));
//..

#include <twl_log.h>

#include <cstddef>
#include <memory_resource>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

namespace twltst {

class ScopedLogObserver : public twl::LogObserver {
  public:
    struct Record {
        twl::Severity    d_severity;
        std::pmr::string d_category;
        std::pmr::string d_message;
    };

    explicit ScopedLogObserver(std::pmr::memory_resource* resource,
                               twl::Severity              minimum = twl::Severity::e_DEBUG);
    ~ScopedLogObserver() override;

    ScopedLogObserver(const ScopedLogObserver&)            = delete;
    ScopedLogObserver& operator=(const ScopedLogObserver&) = delete;
    ScopedLogObserver(ScopedLogObserver&&)                 = delete;
    ScopedLogObserver& operator=(ScopedLogObserver&&)      = delete;

    void publish(const twl::LogRecord& record) override;

    [[nodiscard]] std::size_t size() const;
    [[nodiscard]] std::size_t count(twl::Severity severity) const;

    /// Return true if any captured message contains the specified `text`.
    [[nodiscard]] bool contains(std::string_view text) const;

    /// Return a copy of the record at the specified `index`.
    [[nodiscard]] Record record(std::size_t index) const;

  private:
    mutable std::mutex         d_mutex;
    std::pmr::vector<Record>   d_records;
    twl::Severity              d_minimum;
    twl::Severity              d_previousThreshold;
    twl::LogObserver*          d_previous;
    std::pmr::memory_resource* d_resource;
};

} // namespace twltst

#endif
