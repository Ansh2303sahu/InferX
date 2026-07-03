#pragma once

#include <iosfwd>
#include <mutex>
#include <string_view>

namespace inferx::observability {

class AuditLogger {
  public:
    explicit AuditLogger(std::ostream &output) : output_(output) {}
    void log(std::string_view event, std::string_view tenant_id, std::string_view request_id,
             std::string_view detail = {});

  private:
    std::ostream &output_;
    std::mutex mutex_;
};

} // namespace inferx::observability
