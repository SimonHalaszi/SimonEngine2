#include "Primitive.hpp"

#include "InputManager.hpp"
#include "Renderer.hpp"

#include "MaterialRegistry.hpp"

Primitive::Primitive(const EngineMath::Transform& localTransform, const EngineRender::Material* material) {
	material_ = material;
	edgeMaterial_ = MaterialRegistry::getInstance().getOrRegisterMaterial("edge", EngineRender::Material());
	localTransform_ = localTransform;
}

void Primitive::setMaterial(const EngineRender::Material* material) {
	if (material == nullptr) {
		material = MaterialRegistry::getInstance().getOrRegisterMaterial("null", EngineRender::Material());
	}
	material_ = material;
}

void Primitive::submitShadow() const {
	if (!isAlive() || !isActive() || GPUMesh_ == nullptr) {
		return;
	}

	Renderer::getInstance().submitShadowMesh(*GPUMesh_, getWorldMatrix());
}

void Primitive::onStart() {
	if (material_ == nullptr) {
		material_ = MaterialRegistry::getInstance().getOrRegisterMaterial("null", EngineRender::Material());
	}

	resolveMeshes();
}

void Primitive::draw() const {
	if (GPUMesh_ == nullptr) {
		return;
	}

	if (drawAsSolid_) {
		Renderer::getInstance().submitMesh(
			*GPUMesh_,
			*material_,
			getWorldMatrix(),
			Renderer::DrawMode::Solid
		);
	}
	else {
		Renderer::getInstance().submitMesh(
			*GPUMesh_,
			*edgeMaterial_,
			getWorldMatrix(),
			Renderer::DrawMode::Edges
		);
	}
}

void Primitive::update() {
	const InputManager& input = InputManager::getInstance();

    if (input.isPressed('1')) {
        drawAsSolid_ = false;
    }
    if (input.isPressed('2')) {
        drawAsSolid_ = true;
    }
}

void Primitive::onDestruction() {
	mesh_ = nullptr;
	GPUMesh_ = nullptr;
	material_ = nullptr;
}