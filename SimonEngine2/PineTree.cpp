#include "PineTree.hpp"

#include "ObjMesh.hpp"

#include "MaterialRegistry.hpp"

PineTree::PineTree(const EngineMath::Transform& localTransform, 
    const EngineRender::Material* bark, 
    const EngineRender::Material* leaves, 
    const EngineRender::Material* snow
) {
    localTransform_ = localTransform;
    bark_ = bark;
    leaves_ = leaves;
    snow_ = snow;
}

void PineTree::onStart() {
    MaterialRegistry& materialRegistry = MaterialRegistry::getInstance();

    if (bark_ == nullptr) {
        bark_ = materialRegistry.getOrRegisterMaterial("null", EngineRender::Material());
    }
    if (leaves_ == nullptr) {
        leaves_ = materialRegistry.getOrRegisterMaterial("null", EngineRender::Material());
    }
    if (snow_ == nullptr) {
        snow_ = materialRegistry.getOrRegisterMaterial("null", EngineRender::Material());
    }

    addChild(std::make_unique<ObjMesh>(
        EngineMath::Transform(),
        bark_,
        "../Assets/Objs/PineTrunk.obj"
    ));
    addChild(std::make_unique<ObjMesh>(
        EngineMath::Transform(),
        leaves_,
        "../Assets/Objs/PineLeaves.obj"
    ));

    EngineMath::Transform snowLayer;
    snowLayer.position_.y_ += 0.1f;

    addChild(std::make_unique<ObjMesh>(
        snowLayer,
        snow_,
        "../Assets/Objs/PineLeaves.obj"
    ));
}