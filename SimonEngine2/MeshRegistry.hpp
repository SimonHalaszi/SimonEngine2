#ifndef MESH_REGISTRY_HPP
#define MESH_REGISTRY_HPP

#include <memory>
#include <string>
#include <unordered_map>

#include "EngineUtil.hpp"
#include "EngineRender.hpp"

class MeshRegistry {
	public:
		static MeshRegistry& getInstance() {
			static MeshRegistry instance;
			return instance;
		}

		// CPU primitive meshes
		const EngineUtil::Mesh* createEdge();
		const EngineUtil::Mesh* createRectangularPrism();
		const EngineUtil::Mesh* createPlane(int subdivisions);
		const EngineUtil::Mesh* createCone(int slices);
		const EngineUtil::Mesh* createCylinder(int slices);
		const EngineUtil::Mesh* createEllipsoid(int slices, int stacks);

		const EngineUtil::Mesh* getEdge() const;
		const EngineUtil::Mesh* getRectangularPrism() const;
		const EngineUtil::Mesh* getPlane(int subdivisions) const;
		const EngineUtil::Mesh* getCone(int slices) const;
		const EngineUtil::Mesh* getCylinder(int slices) const;
		const EngineUtil::Mesh* getEllipsoid(int slices, int stacks) const;

		const EngineUtil::Mesh* getOrCreateEdge();
		const EngineUtil::Mesh* getOrCreateRectangularPrism();
		const EngineUtil::Mesh* getOrCreatePlane(int subdivisions);
		const EngineUtil::Mesh* getOrCreateCone(int slices);
		const EngineUtil::Mesh* getOrCreateCylinder(int slices);
		const EngineUtil::Mesh* getOrCreateEllipsoid(int slices, int stacks);

		// CPU OBJ meshes
		const EngineUtil::Mesh* loadObj(const std::string& filepath, const std::string& key = {});
		const EngineUtil::Mesh* getObj(const std::string& key) const;
		const EngineUtil::Mesh* getOrLoadObj(const std::string& filepath, const std::string& key = {});

		// GPU primitive meshes
		const EngineRender::GPUMesh* createGPUEdge();
		const EngineRender::GPUMesh* createGPURectangularPrism();
		const EngineRender::GPUMesh* createGPUPlane(int subdivisions);
		const EngineRender::GPUMesh* createGPUCone(int slices);
		const EngineRender::GPUMesh* createGPUCylinder(int slices);
		const EngineRender::GPUMesh* createGPUEllipsoid(int slices, int stacks);

		const EngineRender::GPUMesh* getGPUEdge() const;
		const EngineRender::GPUMesh* getGPURectangularPrism() const;
		const EngineRender::GPUMesh* getGPUPlane(int subdivisions) const;
		const EngineRender::GPUMesh* getGPUCone(int slices) const;
		const EngineRender::GPUMesh* getGPUCylinder(int slices) const;
		const EngineRender::GPUMesh* getGPUEllipsoid(int slices, int stacks) const;

		const EngineRender::GPUMesh* getOrCreateGPUEdge();
		const EngineRender::GPUMesh* getOrCreateGPURectangularPrism();
		const EngineRender::GPUMesh* getOrCreateGPUPlane(int subdivisions);
		const EngineRender::GPUMesh* getOrCreateGPUCone(int slices);
		const EngineRender::GPUMesh* getOrCreateGPUCylinder(int slices);
		const EngineRender::GPUMesh* getOrCreateGPUEllipsoid(int slices, int stacks);

		// GPU OBJ meshes
		const EngineRender::GPUMesh* createGPUObj(const std::string& key);
		const EngineRender::GPUMesh* getGPUObj(const std::string& key) const;
		const EngineRender::GPUMesh* getOrLoadGPUObj(const std::string& filepath, const std::string& key = {});

		// General GPU mesh operations
		const EngineRender::GPUMesh* createGPUMesh(const std::string& key, const EngineUtil::Mesh& cpuMesh);
		const EngineRender::GPUMesh* getGPUMesh(const std::string& key) const;
		const EngineRender::GPUMesh* getOrCreateGPUMesh(const std::string& key, const EngineUtil::Mesh& cpuMesh);

		void clear();

		MeshRegistry(const MeshRegistry&) = delete;
		MeshRegistry& operator=(const MeshRegistry&) = delete;
		MeshRegistry(const MeshRegistry&&) = delete;
		MeshRegistry& operator=(const MeshRegistry&&) = delete;

	private:
		MeshRegistry() = default;
		~MeshRegistry() = default;

		std::unordered_map<std::string, EngineUtil::Mesh> registry_;
		std::unordered_map<std::string, std::unique_ptr<EngineRender::GPUMesh>> GPURegistry_;
};

#endif