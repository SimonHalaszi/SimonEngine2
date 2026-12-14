#include "Shadow.hpp"

#include <stdexcept>

#include "Engine.hpp"
#include "Renderer.hpp"

Shadow::Shadow(const EngineRender::ShadowSettings& settings) {
	setSettings(settings);
}

void Shadow::setSettings(const EngineRender::ShadowSettings& settings) {
	const auto& center = settings.center_;

	if (settings.mapSize_ <= 0 ||
		settings.halfExtent_ <= 0.0f ||
		settings.lightDistance_ <= 0.0f ||
		settings.near_ <= 0.0f ||
		settings.far_ <= settings.near_ ||
		settings.slopeBias_ < 0.0f ||
		settings.minBias_ < 0.0f) {
		throw std::invalid_argument("Shadow::setSettings: invalid shadow settings");
	}

	settings_ = settings;
}

void Shadow::onStart() {
	Engine::getInstance().getCurrentScene()->addShadow(this);
}

void Shadow::onDestruction() {
	Engine::getInstance().getCurrentScene()->removeShadow(this);
}

void Shadow::submitShadowInfo() const {
	if (!isActive_) {
		return;
	}

	Renderer::getInstance().submitShadow(settings_);
}