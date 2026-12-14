#ifndef DUAL_CAMERA_HPP
#define DUAL_CAMERA_HPP

#include "Object.hpp"

class ObjMesh;

class DualCamera : public Object {
	public:
		DualCamera() = default;

	protected:
		void onStart() override final;
		void update() override final;
		void draw() const override final;
		void submitShadow() const;

	private:
		void applyCameras();

		bool controllingCorner_ = false;

		EngineMath::Vector3 orbitTarget_ = {};
		float orbitDistance_ = 14.0f;
		float orbitYaw_ = 0.0f;
		float orbitPitch_ = -EngineMath::PI / 4.0f;
		ObjMesh* orbitMesh_ = nullptr;

		EngineMath::Vector3 flyPosition_ = { 5.0f, 5.0f, 5.0f };
		float flyYaw_ = EngineMath::PI / 4.0f;
		float flyPitch_ = -EngineMath::PI / 4.0f;
		ObjMesh* flyMesh_ = nullptr;

		float flySpeed_ = 5.0f;
};

#endif