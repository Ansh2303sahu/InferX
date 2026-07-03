#include "inferx/security/api_key_store.hpp"

#include "inferx/security/crypto.hpp"

#include <cstddef>
#include <mutex>
#include <span>

namespace inferx::security {

namespace {

Result<std::string> digest_key(std::string_view key) {
    const auto *bytes = reinterpret_cast<const std::byte *>(key.data());
    return sha256_hex(std::span<const std::byte>{bytes, key.size()});
}

} // namespace

Result<IssuedApiKey> ApiKeyStore::issue(std::string tenant_id, std::string label) {
    if (tenant_id.empty() || label.empty()) {
        return fail(ErrorCode::invalid_argument, "tenant and API key label are required");
    }
    auto token = random_token();
    if (!token)
        return std::unexpected(token.error());
    auto id = random_token(16);
    if (!id)
        return std::unexpected(id.error());
    auto digest = digest_key(*token);
    if (!digest)
        return std::unexpected(digest.error());

    {
        std::unique_lock lock(mutex_);
        tenants_[tenant_id][*id] = Record{std::move(label), std::move(*digest), false};
    }
    return IssuedApiKey{std::move(*id), std::move(*token)};
}

Result<std::string> ApiKeyStore::import_key(std::string tenant_id, std::string label,
                                            std::string_view plaintext_key) {
    if (tenant_id.empty() || label.empty() || plaintext_key.size() < 32) {
        return fail(ErrorCode::invalid_argument,
                    "tenant, label and an API key of at least 32 characters are required");
    }
    auto id = random_token(16);
    if (!id)
        return std::unexpected(id.error());
    auto digest = digest_key(plaintext_key);
    if (!digest)
        return std::unexpected(digest.error());
    {
        std::unique_lock lock(mutex_);
        tenants_[std::move(tenant_id)][*id] = Record{std::move(label), std::move(*digest), false};
    }
    return id;
}

bool ApiKeyStore::authenticate(std::string_view tenant_id, std::string_view plaintext_key) const {
    auto digest = digest_key(plaintext_key);
    if (!digest)
        return false;

    std::shared_lock lock(mutex_);
    const auto tenant = tenants_.find(std::string(tenant_id));
    if (tenant == tenants_.end())
        return false;
    bool matched = false;
    for (const auto &[_, record] : tenant->second) {
        if (!record.revoked)
            matched = static_cast<bool>(matched | constant_time_equal(record.digest, *digest));
    }
    return matched;
}

Status ApiKeyStore::revoke(std::string_view tenant_id, std::string_view key_id) {
    std::unique_lock lock(mutex_);
    const auto tenant = tenants_.find(std::string(tenant_id));
    if (tenant == tenants_.end())
        return fail(ErrorCode::invalid_argument, "tenant not found");
    const auto key = tenant->second.find(std::string(key_id));
    if (key == tenant->second.end())
        return fail(ErrorCode::invalid_argument, "API key not found");
    key->second.revoked = true;
    return {};
}

} // namespace inferx::security
