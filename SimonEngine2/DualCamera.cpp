#include "DualCamera.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <memory>
#include <utility>
#include <filesystem>

#include "Renderer.hpp"
#include "TextureRegistry.hpp"
#include "MaterialRegistry.hpp"
#include "ObjMesh.hpp"
#include "Engine.hpp"
#include "GraphicsAPI.hpp"
#include "InputManager.hpp"
#include "SoundManager.hpp"

namespace {
	constexpr float rotationSpeed = 0.005f;
	constexpr float zoomSpeed = 0.01f;
	constexpr float minDistance = 0.2f;
	constexpr float maxDistance = 500.0f;
	constexpr float pitchLimit = EngineMath::PI * 0.5f - 0.01f;
}

void DualCamera::onStart() {
	Scene* scene = Engine::getInstance().getCurrentScene();
	if (!scene) {
		throw std::logic_error("DualCamera::onStart: no active scene");
	}

	// Texture Paths for Cameras
	const std::vector<std::string> paths = {
		"../Assets/Textures/Camera/Camera.png",
		"../Assets/Textures/Camera/CameraNormal.png",
		"../Assets/Textures/Camera/CameraRoughness.png",
		"../Assets/Textures/Camera/CameraMetalness.png",
	};
	TextureRegistry& textureRegistry = TextureRegistry::getInstance();
	for (const std::string& path : paths) {
		textureRegistry.loadTexture(path, std::filesystem::path(path).stem().string());
	}

	scene->getCamera("main").setPerspective(60.0, 0.1, 1000.0);

	Camera& corner = scene->registerCamera("corner");
	corner.setPerspective(60.0, 0.1, 1000.0);
	scene->addRenderView("corner", 0.6f, 0.6f, 0.4f, 0.4f);

	const EngineRender::Material* material = MaterialRegistry::getInstance().registerMaterial(
		"CameraMaterial",
		EngineRender::Material(
			EngineUtil::ColorRGB(),
			1.0f,
			1.0f,
			"Lit",
			"Camera",
			"CameraNormal",
			"CameraRoughness",
			"CameraMetalness"
		)
	);

	EngineMath::Transform markerTransform;
	markerTransform.scale_ = EngineMath::Vector3(0.2f, 0.2f, 0.2f);

	auto orbitMesh = std::make_unique<ObjMesh>(markerTransform, material, "../Assets/Objs/Camera.obj");
	orbitMesh_ = orbitMesh.get();
	addChild(std::move(orbitMesh));

	auto flyMesh = std::make_unique<ObjMesh>(markerTransform, material, "../Assets/Objs/Camera.obj");
	flyMesh_ = flyMesh.get();
	addChild(std::move(flyMesh));

	applyCameras();
}

void DualCamera::update() {
	const InputManager& input = InputManager::getInstance();

	if (input.isPressed('o')) {
		controllingCorner_ = false;
	}
	if (input.isPressed('i')) {
		controllingCorner_ = true;
	}

	const float dx = static_cast<float>(input.mouseDeltaX());
	const float dy = static_cast<float>(input.mouseDeltaY());

	if (input.isMouseButtonDown(MOUSEBUTTON_LEFT)) {
		float& yaw = controllingCorner_ ? flyYaw_ : orbitYaw_;
		float& pitch = controllingCorner_ ? flyPitch_ : orbitPitch_;

		yaw = std::remainder(yaw - dx * rotationSpeed, 2.0f * EngineMath::PI);
		pitch = std::clamp(pitch - dy * rotationSpeed, -pitchLimit, pitchLimit);
	}

	if (!controllingCorner_ && input.isMouseButtonDown(MOUSEBUTTON_RIGHT)) {
		const float zoom = std::exp(std::clamp(dy * zoomSpeed, -10.0f, 10.0f));
		orbitDistance_ = std::clamp(orbitDistance_ * zoom, minDistance, maxDistance);
	}

	if (controllingCorner_) {
		const EngineMath::Quaternion flyRotation = EngineMath::Quaternion::fromXYZ(flyPitch_, flyYaw_, 0.0f);
		const EngineMath::Vector3 forward = flyRotation.rotate(EngineMath::Vector3(0.0f, 0.0f, -1.0f));
		const EngineMath::Vector3 right = flyRotation.rotate(EngineMath::Vector3(1.0f, 0.0f, 0.0f));

		EngineMath::Vector3 movement;

		if (input.isSpecialKeyDown(mapSpecialKey(GLUT_KEY_UP))) {
			movement += forward;
		}
		if (input.isSpecialKeyDown(mapSpecialKey(GLUT_KEY_DOWN))) {
			movement -= forward;
		}
		if (input.isSpecialKeyDown(mapSpecialKey(GLUT_KEY_LEFT))) {
			movement -= right;
		}
		if (input.isSpecialKeyDown(mapSpecialKey(GLUT_KEY_RIGHT))) {
			movement += right;
		}

		if (movement.lengthSquared() > 0.0f) {
			const float moveStep = flySpeed_ * Engine::getInstance().getDeltaTime();
			flyPosition_ += movement.normalized() * moveStep;
		}
	}

	applyCameras();
}

void DualCamera::draw() const {
	const Renderer& renderer = Renderer::getInstance();
	const Scene* scene = Engine::getInstance().getCurrentScene();
	const Camera* camera = renderer.getPassCamera();

	if (!scene || !camera) {
		throw std::logic_error("DualCamera::draw: no active scene or camera pass");
	}

	const bool showOrbit = camera != &scene->getCamera("main");
	const bool showFly = camera != &scene->getCamera("corner");

	if (orbitMesh_->isDrawing() != showOrbit) {
		orbitMesh_->toggleDrawing();
	}

	if (flyMesh_->isDrawing() != showFly) {
		flyMesh_->toggleDrawing();
	}

	orbitMesh_->submitShadow();
	flyMesh_->submitShadow();
}

void DualCamera::applyCameras() {
	Scene* scene = Engine::getInstance().getCurrentScene();
	if (!scene) {
		throw std::logic_error("DualCamera::applyCameras: no active scene");
	}

	EngineMath::Transform orbitTransform;
	orbitTransform.rotation_ = EngineMath::Quaternion::fromXYZ(orbitPitch_, orbitYaw_, 0.0f);
	orbitTransform.position_ = orbitTarget_ + orbitTransform.rotation_.rotate(EngineMath::Vector3(0.0f, 0.0f, orbitDistance_));

	scene->getCamera("main").setTransform(orbitTransform);

	EngineMath::Transform flyTransform;
	flyTransform.position_ = flyPosition_;
	flyTransform.rotation_ = EngineMath::Quaternion::fromXYZ(flyPitch_, flyYaw_, 0.0f);

	scene->getCamera("corner").setTransform(flyTransform);

	orbitMesh_->setPosition(orbitTransform.position_);
	orbitMesh_->setRotation(orbitTransform.rotation_);

	flyMesh_->setPosition(flyTransform.position_);
	flyMesh_->setRotation(flyTransform.rotation_);

	const EngineMath::Transform& activeTransform = controllingCorner_ ? flyTransform : orbitTransform;
	const EngineMath::Vector3 forward = activeTransform.rotation_.rotate(EngineMath::Vector3(0.0f, 0.0f, -1.0f));
	const EngineMath::Vector3 up = activeTransform.rotation_.rotate(EngineMath::Vector3(0.0f, 1.0f, 0.0f));

	SoundManager& sound = SoundManager::getInstance();
	sound.setListenerPosition(activeTransform.position_);
	sound.setListenerOrientation(forward, up);
}