#ifndef SHADOW_HPP
#define SHADOW_HPP

#include "EngineRender.hpp"
#include "Object.hpp"

class Shadow : public Object {
	public:
		explicit Shadow(const EngineRender::ShadowSettings& settings = {});

		void setSettings(const EngineRender::ShadowSettings& settings);
		const EngineRender::ShadowSettings& getSettings() const { return settings_; }

		void submitShadowInfo() const;

	protected:
		void onStart() override;
		void onDestruction() override;

	private:
		EngineRender::ShadowSettings settings_;
};

#endif