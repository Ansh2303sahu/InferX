#pragma once

#include "inferx/model/model.hpp"

#include <memory>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace inferx {

class ModelRegistry {
  public:
    Status register_model(std::string tenant_id, std::shared_ptr<Model> model, bool activate = true);
    Result<std::shared_ptr<const Model>> get_active(std::string_view tenant_id,
                                                    std::string_view model_name) const;
    Status activate(std::string_view tenant_id, std::string_view model_name, std::string_view version);
    [[nodiscard]] std::vector<std::string> list_versions(std::string_view tenant_id,
                                                         std::string_view model_name) const;

  private:
    struct ModelSet {
        std::unordered_map<std::string, std::shared_ptr<Model>> versions;
        std::string active_version;
    };

    mutable std::shared_mutex mutex_;
    std::unordered_map<std::string, std::unordered_map<std::string, ModelSet>> tenants_;
};

} // namespace inferx
