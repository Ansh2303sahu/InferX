#include "inferx/model/model_registry.hpp"

#include <mutex>

namespace inferx {

Status ModelRegistry::register_model(std::string tenant_id, std::shared_ptr<Model> model,
                                     bool activate_model) {
    if (tenant_id.empty() || !model || model->name.empty() || model->version.empty() || !model->graph) {
        return fail(ErrorCode::invalid_argument, "tenant and complete model metadata are required");
    }
    std::unique_lock lock(mutex_);
    auto &model_set = tenants_[std::move(tenant_id)][model->name];
    if (model_set.versions.contains(model->version)) {
        return fail(ErrorCode::invalid_argument, "model version already exists");
    }
    const std::string version = model->version;
    model_set.versions.emplace(version, std::move(model));
    if (activate_model || model_set.active_version.empty())
        model_set.active_version = version;
    return {};
}

Result<std::shared_ptr<const Model>> ModelRegistry::get_active(std::string_view tenant_id,
                                                               std::string_view model_name) const {
    std::shared_lock lock(mutex_);
    const auto tenant = tenants_.find(std::string(tenant_id));
    if (tenant == tenants_.end())
        return fail(ErrorCode::model_not_found, "tenant has no registered models");
    const auto model = tenant->second.find(std::string(model_name));
    if (model == tenant->second.end() || model->second.active_version.empty()) {
        return fail(ErrorCode::model_not_found, "active model not found");
    }
    const auto version = model->second.versions.find(model->second.active_version);
    if (version == model->second.versions.end()) {
        return fail(ErrorCode::internal_error, "active model version is inconsistent");
    }
    return std::shared_ptr<const Model>{version->second};
}

Status ModelRegistry::activate(std::string_view tenant_id, std::string_view model_name,
                               std::string_view version) {
    std::unique_lock lock(mutex_);
    const auto tenant = tenants_.find(std::string(tenant_id));
    if (tenant == tenants_.end())
        return fail(ErrorCode::model_not_found, "tenant has no registered models");
    const auto model = tenant->second.find(std::string(model_name));
    if (model == tenant->second.end() || !model->second.versions.contains(std::string(version))) {
        return fail(ErrorCode::model_not_found, "requested model version not found");
    }
    model->second.active_version = std::string(version);
    return {};
}

std::vector<std::string> ModelRegistry::list_versions(std::string_view tenant_id,
                                                      std::string_view model_name) const {
    std::shared_lock lock(mutex_);
    std::vector<std::string> versions;
    const auto tenant = tenants_.find(std::string(tenant_id));
    if (tenant == tenants_.end())
        return versions;
    const auto model = tenant->second.find(std::string(model_name));
    if (model == tenant->second.end())
        return versions;
    versions.reserve(model->second.versions.size());
    for (const auto &[version, _] : model->second.versions)
        versions.push_back(version);
    return versions;
}

} // namespace inferx
