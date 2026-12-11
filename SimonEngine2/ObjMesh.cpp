#include "ObjMesh.hpp"

#include "MeshRegistry.hpp"

ObjMesh::ObjMesh(const EngineMath::Transform& localTransform, const EngineRender::Material* material, const std::string& dotObjfilePath)
	: Primitive(localTransform, material), filepath_(dotObjfilePath) {}

const void ObjMesh::resolveMeshes() {
	mesh_ = MeshRegistry::getInstance().getOrLoadObj(filepath_);
	GPUMesh_ = MeshRegistry::getInstance().getOrLoadGPUObj(filepath_);
}