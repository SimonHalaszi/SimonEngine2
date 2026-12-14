#ifndef ROBOT_SCENE_HPP
#define ROBOT_SCENE_HPP

#include "EngineMath.hpp"
#include "EngineRender.hpp"

#include "Scene.hpp"

class RobotScene : public Scene {
	public:
		RobotScene() : Scene(244, Scene::uncappedFrameRate), robotPather_(nullptr), cubemap_(nullptr), pathOption_(0) {}

		~RobotScene() {}

	protected:
		virtual void init() override final;

		virtual void draw() const override final;

		virtual void update() override final;

		virtual void deInit() override final;

	private:
		void buildForest();
		void buildRandomPath();

		void setUpBaseEnvironment();

		Object* robotPather_;
		Object* cubemap_;
		Object* shadow_;
		int pathOption_;
};

#endif