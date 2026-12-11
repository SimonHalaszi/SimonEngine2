#include "RectangularPrism.hpp"

#include "MeshRegistry.hpp"

RectangularPrism::RectangularPrism(const EngineMath::Transform& localTransform, const EngineRender::Material* material)
	: Primitive(localTransform, material) {}

const void RectangularPrism::resolveMeshes() {
	mesh_ = MeshRegistry::getInstance().getOrCreateRectangularPrism();
	GPUMesh_ = MeshRegistry::getInstance().getOrCreateGPURectangularPrism();
}