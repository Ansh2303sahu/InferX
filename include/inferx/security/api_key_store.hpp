#pragma once

#include "inferx/core/error.hpp"

#include <shared_mutex>
#include <string>
#include <string_view>
#include <unordered_map>

namespace inferx::security {

struct IssuedApiKey {
    std::string key_id;
    std::string plaintext_key;
};

class ApiKeyStore {
  public:
    Result<IssuedApiKey> issue(std::string tenant_id, std::string label);
    Result<std::string> import_key(std::string tenant_id, std::string label, std::string_view plaintext_key);
    bool authenticate(std::string_view tenant_id, std::string_view plaintext_key) const;
    Status revoke(std::string_view tenant_id, std::string_view key_id);

  private:
    struct Record {
        std::string label;
        std::string digest;
        bool revoked{false};
    };

    mutable std::shared_mutex mutex_;
    std::unordered_map<std::string, std::unordered_map<std::string, Record>> tenants_;
};

} // namespace inferx::security
