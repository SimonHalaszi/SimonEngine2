#include "MaterialRegistry.hpp"

#include <iostream>
#include <utility>

const EngineRender::Material* MaterialRegistry::registerMaterial(const std::string& key, const EngineRender::Material& material) {
    if (materials_.find(key) != materials_.end()) {
        std::cout << "MaterialRegistry::registerMaterial : Key already registered: " << key << std::endl;
        return nullptr;
    }

    EngineRender::Material initialized = material;
    initialized.init();

    const auto inserted = materials_.emplace(key, std::move(initialized));

    std::cout << "MaterialRegistry::registerMaterial : Material registered with key " << key << std::endl;

    return &inserted.first->second;
}

const EngineRender::Material* MaterialRegistry::getOrRegisterMaterial(const std::string& key, const EngineRender::Material& material) {
    const auto found = materials_.find(key);
    if (found != materials_.end()) {
        return &found->second;
    }

    return registerMaterial(key, material);
}

const EngineRender::Material* MaterialRegistry::getMaterial(const std::string& key) const {
    const auto found = materials_.find(key);
    if (found != materials_.end()) {
        return &found->second;
    }

    std::cout << "MaterialRegistry::getMaterial : Failed to get " << key << std::endl;

    return nullptr;
}

void MaterialRegistry::clear() {
    materials_.clear();
}