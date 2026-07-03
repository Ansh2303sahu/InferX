#include "inferx/observability/audit_logger.hpp"

#include <chrono>
#include <iomanip>
#include <ostream>
#include <sstream>

namespace inferx::observability {

namespace {

std::string escape_json(std::string_view value) {
    std::string output;
    output.reserve(value.size());
    for (char character : value) {
        switch (character) {
        case '"':
            output += "\\\"";
            break;
        case '\\':
            output += "\\\\";
            break;
        case '\n':
            output += "\\n";
            break;
        case '\r':
            output += "\\r";
            break;
        case '\t':
            output += "\\t";
            break;
        default:
            if (static_cast<unsigned char>(character) >= 0x20U)
                output += character;
        }
    }
    return output;
}

} // namespace

void AuditLogger::log(std::string_view event, std::string_view tenant_id, std::string_view request_id,
                      std::string_view detail) {
    const auto timestamp = std::chrono::system_clock::now().time_since_epoch();
    const auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(timestamp).count();
    std::lock_guard lock(mutex_);
    output_ << "{\"timestamp_unix_ms\":" << milliseconds << ",\"event\":\"" << escape_json(event)
            << "\",\"tenant_id\":\"" << escape_json(tenant_id) << "\",\"request_id\":\""
            << escape_json(request_id) << "\",\"detail\":\"" << escape_json(detail) << "\"}\n";
    output_.flush();
}

} // namespace inferx::observability
