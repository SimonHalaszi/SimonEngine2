#ifndef PINE_TREE_HPP
#define PINE_TREE_HPP

#include "EngineMath.hpp"
#include "EngineRender.hpp"

#include "Object.hpp"

class PineTree : public Object {
	public:
		PineTree(const EngineMath::Transform& localTransform,
			const EngineRender::Material* bark,
			const EngineRender::Material* leaves,
			const EngineRender::Material* snow
		);

	protected:
		void onStart() override final;

	private:
		const EngineRender::Material* bark_ = nullptr;
		const EngineRender::Material* leaves_ = nullptr;
		const EngineRender::Material* snow_ = nullptr;
};

#endif 
