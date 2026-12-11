#include "Ellipsoid.hpp"

#include "MeshRegistry.hpp"

Ellipsoid::Ellipsoid(const EngineMath::Transform& localTransform, const EngineRender::Material* material, int slices, int stacks)
	: Primitive(localTransform, material), slices_(slices), stacks_(stacks) {}

const void Ellipsoid::resolveMeshes() {
	mesh_ = MeshRegistry::getInstance().getOrCreateEllipsoid(slices_, stacks_);
	GPUMesh_ = MeshRegistry::getInstance().getOrCreateGPUEllipsoid(slices_, stacks_);
}