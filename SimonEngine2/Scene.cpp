#include "Scene.hpp"

#include <stdexcept>
#include <utility>

#include "Renderer.hpp"

#include "MaterialRegistry.hpp"
#include "MeshRegistry.hpp"
#include "TextureRegistry.hpp"
#include "SoundManager.hpp"

void Scene::addRootObject(std::unique_ptr<Object> object) {
	if (!object) {
		throw std::invalid_argument("Scene::addRootObject: object cannot be null");
	}

	if (object->hasParent()) {
		throw std::runtime_error("Scene::addRootObject: root object cannot have a parent");
	}

	if (isCurrentlyUpdating_) {
		pendingRootObjects_.push_back(std::move(object));
		return;
	}

	adoptRootObject(std::move(object));
}

void Scene::sceneInit() {
	Renderer::getInstance().init();
	init();
}

void Scene::sceneDeInit() {
	for (auto& rootObject : rootObjects_) {
		rootObject->rootOnDestruction();
	}

	rootObjects_.clear();
	pendingRootObjects_.clear();

	deInit();

	Renderer::getInstance().clear();
	MaterialRegistry::getInstance().clear();
	MeshRegistry::getInstance().clear();
	TextureRegistry::getInstance().clear();
	SoundManager::getInstance().clear();
}

void Scene::sceneSubmit() const {
	for (Light* light : lightObjects_) {
		if (light->isAlive() && light->isActive()) {
			light->submitLightInfo();
		}
	}

	for (CubeMap* cubeMap : cubeMapObjects_) {
		if (cubeMap->isAlive() && cubeMap->isActive()) {
			cubeMap->submitCubeMapInfo();
		}
	}

	if (shadow_) {
		if (shadow_->isAlive() && shadow_->isActive()) {
			shadow_->submitShadowInfo();
		}
	}

	draw();

	for (auto& rootObject : rootObjects_) {
		rootObject->rootDraw();
	}

	if (skybox_) {
		if (skybox_->isAlive() && skybox_->isActive()) {
			skybox_->submitSkyboxInfo();
		}
	}
}

Camera& Scene::registerCamera(const std::string& key, const Camera& camera) {
	if (key.empty()) {
		throw std::invalid_argument("Scene::registerCamera: key cannot be empty");
	}

	auto inserted = cameras_.emplace(key, camera);

	if (!inserted.second) {
		throw std::runtime_error("Scene::registerCamera: camera key already registered: " + key);
	}

	return inserted.first->second;
}

Camera& Scene::getCamera(const std::string& key) {
	auto it = cameras_.find(key);

	if (it == cameras_.end()) {
		throw std::runtime_error("Scene::getCamera: no camera registered with key: " + key);
	}

	return it->second;
}

const Camera& Scene::getCamera(const std::string& key) const {
	auto it = cameras_.find(key);

	if (it == cameras_.end()) {
		throw std::runtime_error("Scene::getCamera: no camera registered with key: " + key);
	}

	return it->second;
}

Camera& Scene::getOrRegisterCamera(const std::string& key, const Camera& camera) {
	auto it = cameras_.find(key);

	if (it != cameras_.end()) {
		return it->second;
	}

	return registerCamera(key, camera);
}

void Scene::addRenderView(const std::string& cameraKey, float x, float y, float width, float height) {
	if (x < 0.0f || y < 0.0f || width <= 0.0f || height <= 0.0f || width > 1.0f || height > 1.0f || x > 1.0f - width || y > 1.0f - height) {
		throw std::invalid_argument("Scene::addRenderView : viewport must have positive dimensions and fit within normalized window bounds");
	}

	getCamera(cameraKey);

	renderViews_.push_back({ cameraKey, x, y, width, height });
}

void Scene::sceneUpdate() {
	update();

	isCurrentlyUpdating_ = true;

	for (auto& rootObject : rootObjects_) {
		rootObject->rootUpdate();
	}

	isCurrentlyUpdating_ = false;

	for (auto it = rootObjects_.begin(); it != rootObjects_.end();) {
		Object* rootObject = it->get();

		if (!rootObject->isAlive()) {
			rootObject->rootOnDestruction();
			it = rootObjects_.erase(it);
		}
		else {
			++it;
		}
	}

	processPendingRootObjects();
}

void Scene::adoptRootObject(std::unique_ptr<Object> object) {
	rootObjects_.push_back(std::move(object));

	Object* addedObject = rootObjects_.back().get();

	addedObject->rootOnStart();
	addedObject->invalidateWorldTransform();
	addedObject->updateWorldTransform();
}

void Scene::processPendingRootObjects() {
	for (auto& object : pendingRootObjects_) {
		adoptRootObject(std::move(object));
	}

	pendingRootObjects_.clear();
}

void Scene::addLight(Light* light) {
	lightObjects_.push_back(light);
}

void Scene::removeLight(Light* light) {
	for (auto it = lightObjects_.begin(); it != lightObjects_.end(); ++it) {
		if (light == *it) {
			lightObjects_.erase(it);
			return;
		}
	}
}

void Scene::addCubeMap(CubeMap* cubeMap) {
	cubeMapObjects_.push_back(cubeMap);
}

void Scene::removeCubeMap(CubeMap* cubeMap) {
	for (auto it = cubeMapObjects_.begin(); it != cubeMapObjects_.end(); ++it) {
		if (*it == cubeMap) {
			cubeMapObjects_.erase(it);
			return;
		}
	}
}

void Scene::addShadow(Shadow* shadow) {
	if (!shadow) {
		throw std::invalid_argument("Scene::addShadow: shadow cannot be null");
	}
	if (shadow_ && shadow_ != shadow) {
		throw std::runtime_error("Scene::addShadow: scene already has a shadow");
	}

	shadow_ = shadow;
}

void Scene::removeShadow(Shadow* shadow) {
	if (shadow_ == shadow) {
		shadow_ = nullptr;
	}
}

void Scene::addSkybox(Skybox* skybox) {
	if (!skybox) {
		throw std::invalid_argument("Scene::addSkybox: skybox cannot be null");
	}
	if (skybox_ && skybox_ != skybox) {
		throw std::runtime_error("Scene::addSkybox: scene already has a skybox");
	}

	skybox_ = skybox;
}

void Scene::removeSkybox(Skybox* skybox) {
	if (skybox_ == skybox) {
		skybox_ = nullptr;
	}
}