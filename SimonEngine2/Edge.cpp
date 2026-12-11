#include "Edge.hpp"

#include "Renderer.hpp"

#include "MeshRegistry.hpp"

Edge::Edge(const EngineMath::Transform& localTransform, const EngineRender::Material* material)
	: Primitive(localTransform, material) {}

const void Edge::resolveMeshes() {
	mesh_ = MeshRegistry::getInstance().getOrCreateEdge();
	GPUMesh_ = MeshRegistry::getInstance().getOrCreateGPUEdge();
}

void Edge::draw() const {
	if (GPUMesh_ == nullptr) {
		return;
	}

	if (drawAsSolid_) {
		Renderer::getInstance().submitMesh(
			*GPUMesh_,
			*material_,
			getWorldMatrix(),
			Renderer::DrawMode::Edges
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