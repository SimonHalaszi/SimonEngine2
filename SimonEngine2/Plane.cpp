#include "Plane.hpp"

#include "MeshRegistry.hpp"

Plane::Plane(const EngineMath::Transform& localTransform, const EngineRender::Material* material, int subdivisions)
	: Primitive(localTransform, material), subdivisions_(subdivisions) {}

const void Plane::resolveMeshes() {
	mesh_ = MeshRegistry::getInstance().getOrCreatePlane(subdivisions_);
	GPUMesh_ = MeshRegistry::getInstance().getOrCreateGPUPlane(subdivisions_);
}