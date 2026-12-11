#include "Cylinder.hpp"

#include "MeshRegistry.hpp"

Cylinder::Cylinder(const EngineMath::Transform& localTransform, const EngineRender::Material* material, int slices)
	: Primitive(localTransform, material), slices_(slices) {}

const void Cylinder::resolveMeshes() {
	mesh_ = MeshRegistry::getInstance().getOrCreateCylinder(slices_);
	GPUMesh_ = MeshRegistry::getInstance().getOrCreateGPUCylinder(slices_);
}