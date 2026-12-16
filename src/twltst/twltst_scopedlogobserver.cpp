// twltst_scopedlogobserver.cpp                                     -*-C++-*-
#include <twltst_scopedlogobserver.h>

#include <algorithm>

namespace twltst {

ScopedLogObserver::ScopedLogObserver(std::pmr::memory_resource* resource, twl::Severity minimum)
    : d_records(resource)
    , d_minimum(minimum)
    , d_previousThreshold(twl::Log::threshold())
    , d_previous(twl::Log::setObserver(this))
    , d_resource(resource)
{
    // Capture everything at or above 'minimum', even if the global threshold
    // is higher; the previous threshold is restored on destruction.
    twl::Log::setThreshold(minimum);
}

ScopedLogObserver::~ScopedLogObserver()
{
    twl::Log::setObserver(d_previous);
    twl::Log::setThreshold(d_previousThreshold);
}

void ScopedLogObserver::publish(const twl::LogRecord& record)
{
    if (record.d_severity < d_minimum) {
        return;
    }
    const std::lock_guard lock(d_mutex);
    d_records.push_back(Record{record.d_severity, std::pmr::string(record.d_category, d_resource),
                               std::pmr::string(record.d_message, d_resource)});
}

std::size_t ScopedLogObserver::size() const
{
    const std::lock_guard lock(d_mutex);
    return d_records.size();
}

std::size_t ScopedLogObserver::count(twl::Severity severity) const
{
    const std::lock_guard lock(d_mutex);
    return static_cast<std::size_t>(
        std::count_if(d_records.begin(), d_records.end(),
                      [severity](const Record& r) { return r.d_severity == severity; }));
}

bool ScopedLogObserver::contains(std::string_view text) const
{
    const std::lock_guard lock(d_mutex);
    return std::any_of(d_records.begin(), d_records.end(), [text](const Record& r) {
        return r.d_message.find(text) != std::pmr::string::npos;
    });
}

ScopedLogObserver::Record ScopedLogObserver::record(std::size_t index) const
{
    const std::lock_guard lock(d_mutex);
    const Record&         r = d_records.at(index);
    // Copy with the observer's resource: a plain copy of a pmr::string would
    // use the default resource and trip the test guard's check.
    return Record{r.d_severity, std::pmr::string(r.d_category, d_resource),
                  std::pmr::string(r.d_message, d_resource)};
}

} // namespace twltst
