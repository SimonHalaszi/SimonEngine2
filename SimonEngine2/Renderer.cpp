#include "Renderer.hpp"

#include <cstring>
#include <stdexcept>
#include <iostream>

#include "EngineShader.hpp"

#include "MeshRegistry.hpp"

#include "Camera.hpp"

void Renderer::init() {
	getOrLoadShader("../Shaders/Lit.vert", "../Shaders/Lit.frag", "Lit");
	getOrLoadShader("../Shaders/Basic.vert", "../Shaders/Color.frag", "Basic");
}

std::string Renderer::makeShaderKey(const std::string& vertPath, const std::string& fragPath) {
	return std::to_string(vertPath.size()) + ":" + vertPath + fragPath;
}

GLuint Renderer::loadShader(const std::string& vertPath, const std::string& fragPath, const std::string& key) {
	const std::string shaderKey = key.empty() ? makeShaderKey(vertPath, fragPath) : key;

	if (programRegistry_.find(shaderKey) != programRegistry_.end()) {
		throw std::runtime_error("Renderer::loadShader: shader key already registered: " + shaderKey);
	}

	ShaderProgram program;
	program.id_ = EngineShader::loadProgram(vertPath, fragPath);

	if (program.id_ == 0) {
		throw std::runtime_error("Renderer::loadShader: failed to load shader: " + shaderKey);
	}

	try {
		program.viewProjLocation_ = glGetUniformLocation(program.id_, "uViewProjection");
		program.modelLocation_ = glGetUniformLocation(program.id_, "uModel");
		program.colorLocation_ = glGetUniformLocation(program.id_, "uColor");
		program.textureLocation_ = glGetUniformLocation(program.id_, "uTexture");
		program.normalTextureLocation_ = glGetUniformLocation(program.id_, "uNormalTexture");
		program.roughnessTextureLocation_ = glGetUniformLocation(program.id_, "uRoughnessTexture");
		program.metallicTextureLocation_ = glGetUniformLocation(program.id_, "uMetallicTexture");
		program.timeLocation_ = glGetUniformLocation(program.id_, "uTime");
		program.resolutionLocation_ = glGetUniformLocation(program.id_, "uResolution");
		program.uvScaleLocation_ = glGetUniformLocation(program.id_, "uUvScale");
		program.hasTextureLocation_ = glGetUniformLocation(program.id_, "uHasTexture");
		program.hasNormalTextureLocation_ = glGetUniformLocation(program.id_, "uHasNormalTexture");
		program.hasRoughnessTextureLocation_ = glGetUniformLocation(program.id_, "uHasRoughnessTexture");
		program.hasMetallicTextureLocation_ = glGetUniformLocation(program.id_, "uHasMetallicTexture");
		program.roughnessLocation_ = glGetUniformLocation(program.id_, "uRoughness");
		program.metallicLocation_ = glGetUniformLocation(program.id_, "uMetallic");
		program.viewPositionLocation_ = glGetUniformLocation(program.id_, "uViewPosition");
		program.cubeMapLocation_ = glGetUniformLocation(program.id_, "uCubeMap");
		program.hasCubeMapLocation_ = glGetUniformLocation(program.id_, "uHasCubeMap");
		program.ambientColorLocation_ = glGetUniformLocation(program.id_, "uAmbientColor");
		program.ambientIntensityLocation_ = glGetUniformLocation(program.id_, "uAmbientIntensity");
		program.shadowMapLocation_ = glGetUniformLocation(program.id_, "uShadowMap");
		program.hasShadowMapLocation_ = glGetUniformLocation(program.id_, "uHasShadowMap");
		program.lightViewProjectionLocation_ = glGetUniformLocation(program.id_, "uLightViewProjection");
		program.shadowSlopeBiasLocation_ = glGetUniformLocation(program.id_, "uShadowSlopeBias");
		program.shadowMinBiasLocation_ = glGetUniformLocation(program.id_, "uShadowMinBias");

		program.directionalLightCountLocation_ = glGetUniformLocation(program.id_, "uDirectionalLightCount");
		for (int i = 0; i < maxDirectionalLights_; ++i) {
			const std::string prefix = "uDirectionalLights[" + std::to_string(i) + "].";
			auto& locations = program.directionalLightLocations_[i];

			locations.direction_ = glGetUniformLocation(program.id_, (prefix + "direction").c_str());
			locations.color_ = glGetUniformLocation(program.id_, (prefix + "color").c_str());
			locations.intensity_ = glGetUniformLocation(program.id_, (prefix + "intensity").c_str());
		}

		program.pointLightCountLocation_ = glGetUniformLocation(program.id_, "uPointLightCount");
		if (program.pointLightCountLocation_ != -1) {
			for (int i = 0; i < maxPointLights_; ++i) {
				const std::string prefix = "uPointLights[" + std::to_string(i) + "].";
				auto& locations = program.pointLightLocations_[i];

				locations.position_ = glGetUniformLocation(program.id_, (prefix + "position").c_str());
				locations.color_ = glGetUniformLocation(program.id_, (prefix + "color").c_str());
				locations.intensity_ = glGetUniformLocation(program.id_, (prefix + "intensity").c_str());
				locations.range_ = glGetUniformLocation(program.id_, (prefix + "range").c_str());
			}
		}

		program.spotLightCountLocation_ = glGetUniformLocation(program.id_, "uSpotLightCount");
		if (program.spotLightCountLocation_ != -1) {
			for (int i = 0; i < maxSpotLights_; ++i) {
				const std::string prefix = "uSpotLights[" + std::to_string(i) + "].";
				auto& locations = program.spotLightLocations_[i];

				locations.position_ = glGetUniformLocation(program.id_, (prefix + "position").c_str());
				locations.direction_ = glGetUniformLocation(program.id_, (prefix + "direction").c_str());
				locations.color_ = glGetUniformLocation(program.id_, (prefix + "color").c_str());
				locations.intensity_ = glGetUniformLocation(program.id_, (prefix + "intensity").c_str());
				locations.range_ = glGetUniformLocation(program.id_, (prefix + "range").c_str());
				locations.innerConeCos_ = glGetUniformLocation(program.id_, (prefix + "innerConeCos").c_str());
				locations.outerConeCos_ = glGetUniformLocation(program.id_, (prefix + "outerConeCos").c_str());
			}
		}

		if (program.viewProjLocation_ == -1 || program.modelLocation_ == -1) {
			throw std::runtime_error("Renderer::loadShader: shader must use uViewProjection and uModel: " + shaderKey);
		}

		programRegistry_.emplace(shaderKey, program);
	}
	catch (...) {
		glDeleteProgram(program.id_);
		throw;
	}

	return program.id_;
}

GLuint Renderer::getShader(const std::string& key) const {
	auto it = programRegistry_.find(key);

	if (it == programRegistry_.end()) {
		std::cout << "Renderer::getShader : No shader registered with key " << key << std::endl;
		return 0;
	}

	return it->second.id_;
}

GLuint Renderer::getOrLoadShader(const std::string& vertPath, const std::string& fragPath, const std::string& key) {
	const std::string shaderKey = key.empty() ? makeShaderKey(vertPath, fragPath) : key;
	auto it = programRegistry_.find(shaderKey);

	if (it != programRegistry_.end()) {
		return it->second.id_;
	}

	return loadShader(vertPath, fragPath, key);
}

bool Renderer::beginPass(const Camera& camera, int x, int y, int width, int height, float time, const EngineUtil::ColorRGB& ambientColor, float ambientIntensity) {
	if (passActive_) {
		throw std::logic_error("Renderer::beginPass: a pass is already active");
	}

	if (width <= 0 || height <= 0) {
		return false;
	}

	const float aspect = static_cast<float>(width) / static_cast<float>(height);

	viewProjection_ = camera.getViewProjectionMatrix(aspect);

	EngineMath::Matrix4 skyboxView = camera.getViewMatrix();
	skyboxView.m_[12] = 0.0f;
	skyboxView.m_[13] = 0.0f;
	skyboxView.m_[14] = 0.0f;

	const EngineMath::Matrix4 skyboxProjection =
		camera.getProjectionMode() == Camera::ProjectionMode::Ortho
		? EngineMath::Matrix4::perspective(EngineMath::degreesToRadians(90.0f), aspect, 0.1f, 10.0f)
		: camera.getProjectionMatrix(aspect);

	skyboxViewProjection_ = skyboxProjection * skyboxView;

	viewPosition_ = camera.getPosition();
	passTime_ = time;
	passResolutionX_ = static_cast<float>(width);
	passResolutionY_ = static_cast<float>(height);
	ambientColor_ = ambientColor;
	ambientIntensity_ = ambientIntensity;

	glViewport(x, y, width, height);

	lights_.clear();
	cubeMaps_.clear();
	shadowSubmitted_ = false;
	shadowMapReady_ = false;

	resetBindingCache();
	passActive_ = true;
	passCamera_ = &camera;
	return true;
}

void Renderer::endPass() {
	drawQueue_.clear();
	skyboxTexture_ = 0;

	glBindVertexArray(0);
	glUseProgram(0);

	for (GLuint unit = 0; unit < 6; ++unit) {
		glBindSampler(unit, 0);
		glActiveTexture(GL_TEXTURE0 + unit);
		glBindTexture(GL_TEXTURE_2D, 0);
	}

	glActiveTexture(GL_TEXTURE4);
	glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
	glActiveTexture(GL_TEXTURE0);

	resetBindingCache();
	passCamera_ = nullptr;
	passActive_ = false;
}

void Renderer::drawMesh(const EngineRender::GPUMesh& mesh, const EngineRender::Material& material, const EngineMath::Matrix4& model, DrawMode mode) const {
	if (!passActive_) {
		throw std::logic_error("Renderer::drawMesh: no active render pass");
	}

	GLuint indexBuffer = 0;
	GLsizei indexCount = 0;
	GLenum topology = GL_TRIANGLES;

	if (mode == DrawMode::Solid) {
		indexBuffer = mesh.faceIndexBuffer_;
		indexCount = mesh.faceIndexCount_;
		topology = GL_TRIANGLES;
	}
	if (mode == DrawMode::Edges) {
		indexBuffer = mesh.edgeIndexBuffer_;
		indexCount = mesh.edgeIndexCount_;
		topology = GL_LINES;
	}

	if (mesh.vao_ == 0 || indexBuffer == 0 || indexCount <= 0) {
		return;
	}

	const auto found = programRegistry_.find(material.shader_);
	if (found == programRegistry_.end()) {
		throw std::runtime_error("Renderer::drawMesh: unknown shader: " + material.shader_);
	}

	const ShaderProgram& program = found->second;

	if (program.id_ != boundProgram_) {
		glUseProgram(program.id_);
		glUniformMatrix4fv(program.viewProjLocation_, 1, GL_FALSE, viewProjection_.data());

		if (program.viewPositionLocation_ != -1) {
			glUniform3f(program.viewPositionLocation_, viewPosition_.x_, viewPosition_.y_, viewPosition_.z_);
		}

		if (program.timeLocation_ != -1) {
			glUniform1f(program.timeLocation_, passTime_);
		}

		if (program.resolutionLocation_ != -1) {
			glUniform2f(program.resolutionLocation_, passResolutionX_, passResolutionY_);
		}

		if (program.ambientColorLocation_ != -1) {
			glUniform3f(program.ambientColorLocation_, ambientColor_.r_, ambientColor_.g_, ambientColor_.b_);
		}

		if (program.ambientIntensityLocation_ != -1) {
			glUniform1f(program.ambientIntensityLocation_, ambientIntensity_);
		}

		uploadLights(program);
		uploadShadow(program);

		boundProgram_ = program.id_;
	}

	glUniformMatrix4fv(program.modelLocation_, 1, GL_FALSE, model.data());

	if (program.colorLocation_ != -1) {
		glUniform4f(program.colorLocation_, material.color_.r_, material.color_.g_, material.color_.b_, 1.0f);
	}

	if (program.uvScaleLocation_ != -1) {
		glUniform2f(program.uvScaleLocation_, material.uvScaleU_, material.uvScaleV_);
	}

	if (program.hasTextureLocation_ != -1) {
		glUniform1i(program.hasTextureLocation_, material.albedoTexture_ != 0 ? GL_TRUE : GL_FALSE);
	}

	if (program.textureLocation_ != -1) {
		glUniform1i(program.textureLocation_, 0);
	}

	if (program.hasNormalTextureLocation_ != -1) {
		glUniform1i(program.hasNormalTextureLocation_, material.normalTexture_ != 0 ? GL_TRUE : GL_FALSE);
	}

	if (program.normalTextureLocation_ != -1) {
		glUniform1i(program.normalTextureLocation_, 1);
	}

	if (program.hasRoughnessTextureLocation_ != -1) {
		glUniform1i(program.hasRoughnessTextureLocation_, material.roughnessTexture_ != 0 ? GL_TRUE : GL_FALSE);
	}

	if (program.roughnessTextureLocation_ != -1) {
		glUniform1i(program.roughnessTextureLocation_, 2);
	}

	if (program.hasMetallicTextureLocation_ != -1) {
		glUniform1i(program.hasMetallicTextureLocation_, material.metallicTexture_ != 0 ? GL_TRUE : GL_FALSE);
	}

	if (program.metallicTextureLocation_ != -1) {
		glUniform1i(program.metallicTextureLocation_, 3);
	}

	if (program.roughnessLocation_ != -1) {
		glUniform1f(program.roughnessLocation_, material.roughness_);
	}

	if (program.metallicLocation_ != -1) {
		glUniform1f(program.metallicLocation_, material.metallic_);
	}

	const GLuint textures[] = {
		material.albedoTexture_,
		material.normalTexture_,
		material.roughnessTexture_,
		material.metallicTexture_
	};

	GLuint sampler = 0;
	for (GLuint unit = 0; unit < 4; ++unit) {
		if (textures[unit] != 0 && sampler == 0) {
			sampler = getOrCreateSampler(material.wrapS_, material.wrapT_);
		}

		glActiveTexture(GL_TEXTURE0 + unit);
		glBindTexture(GL_TEXTURE_2D, textures[unit]);
		glBindSampler(unit, textures[unit] != 0 ? sampler : 0);
	}

	const GLuint cubeMap = findNearestCubeMap(model);

	if (program.hasCubeMapLocation_ != -1) {
		glUniform1i(program.hasCubeMapLocation_, cubeMap != 0 ? GL_TRUE : GL_FALSE);
	}

	if (program.cubeMapLocation_ != -1) {
		glUniform1i(program.cubeMapLocation_, 4);
	}

	glActiveTexture(GL_TEXTURE4);
	glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMap);
	glBindSampler(4, 0);
	glActiveTexture(GL_TEXTURE0);

	if (mesh.vao_ != boundVAO_) {
		glBindVertexArray(mesh.vao_);
		boundVAO_ = mesh.vao_;
		boundElementBuffer_ = 0;
	}

	if (indexBuffer != boundElementBuffer_) {
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBuffer);
		boundElementBuffer_ = indexBuffer;
	}

	glDrawElements(topology, indexCount, GL_UNSIGNED_INT, nullptr);
}

void Renderer::submitMesh(const EngineRender::GPUMesh& mesh, const EngineRender::Material& material, const EngineMath::Matrix4& model, DrawMode mode) {
	if (!passActive_) {
		throw std::logic_error("Renderer::submitMesh: no active render pass");
	}

	drawQueue_.push_back({ &mesh, &material, model, mode });
}

void Renderer::submitShadowMesh(const EngineRender::GPUMesh& mesh, const EngineMath::Matrix4& model) {
	if (!passActive_) {
		throw std::logic_error("Renderer::submitShadowMesh: no active render pass");
	}

	drawQueue_.push_back({ &mesh, nullptr, model, DrawMode::Solid, true });
}

void Renderer::drawScene() {
	if (!passActive_) {
		throw std::logic_error("Renderer::drawScene: no active render pass");
	}

	for (const DrawCommand& command : drawQueue_) {
		if (!command.shadowOnly_) {
			drawMesh(*command.mesh_, *command.material_, command.model_, command.mode_);
		}
	}

	if (skyboxTexture_ != 0) {
		drawSkybox(skyboxTexture_);
	}
}

void Renderer::submitSkybox(GLuint textureID) {
	if (!passActive_) {
		throw std::logic_error("Renderer::submitSkybox: no active render pass");
	}
	if (textureID == 0) {
		throw std::invalid_argument("Renderer::submitSkybox: texture ID cannot be zero");
	}
	if (skyboxTexture_ != 0) {
		throw std::logic_error("Renderer::submitSkybox: a skybox is already submitted");
	}

	skyboxTexture_ = textureID;
}

void Renderer::submitShadow(const EngineRender::ShadowSettings& settings) {
	if (!passActive_) {
		throw std::logic_error("Renderer::submitShadow: no active render pass");
	}

	if (shadowSubmitted_) {
		throw std::logic_error("Renderer::submitShadow: shadow settings already submitted");
	}

	shadowSettings_ = settings;
	shadowSubmitted_ = true;
}

void Renderer::drawSkybox(GLuint textureID) {
	if (!passActive_) {
		throw std::logic_error("Renderer::drawSkybox: no active render pass");
	}
	if (textureID == 0) {
		throw std::invalid_argument("Renderer::drawSkybox: texture ID cannot be zero");
	}

	const std::string vertPath = "../Shaders/Skybox.vert";
	const std::string fragPath = "../Shaders/Skybox.frag";
	const std::string shaderKey = makeShaderKey(vertPath, fragPath);
	getOrLoadShader(vertPath, fragPath);

	const ShaderProgram& program = programRegistry_.at(shaderKey);
	const EngineRender::GPUMesh* mesh = MeshRegistry::getInstance().getOrCreateGPURectangularPrism();

	if (!mesh || mesh->vao_ == 0) {
		throw std::runtime_error("Renderer::drawSkybox: failed to get vertex array");
	}

	GLint previousDepthFunc = GL_LESS;
	GLboolean previousDepthMask = GL_TRUE;
	GLdouble previousDepthRange[2] = {};
	const GLboolean cullingWasEnabled = glIsEnabled(GL_CULL_FACE);

	glGetIntegerv(GL_DEPTH_FUNC, &previousDepthFunc);
	glGetBooleanv(GL_DEPTH_WRITEMASK, &previousDepthMask);
	glGetDoublev(GL_DEPTH_RANGE, previousDepthRange);

	glUseProgram(program.id_);
	glUniformMatrix4fv(program.viewProjLocation_, 1, GL_FALSE, skyboxViewProjection_.data());

	const EngineMath::Matrix4 model = EngineMath::Matrix4::identity();
	glUniformMatrix4fv(program.modelLocation_, 1, GL_FALSE, model.data());

	if (program.cubeMapLocation_ != -1) {
		glUniform1i(program.cubeMapLocation_, 4);
	}

	glActiveTexture(GL_TEXTURE4);
	glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);
	glBindSampler(4, 0);

	glDepthFunc(GL_LEQUAL);
	glDepthMask(GL_FALSE);
	glDepthRange(1.0, 1.0);
	glDisable(GL_CULL_FACE);

	// Core OpenGL requires a VAO, but the shader generates its own vertices.
	glBindVertexArray(mesh->vao_);
	glDrawArrays(GL_TRIANGLES, 0, 3);

	glDepthRange(previousDepthRange[0], previousDepthRange[1]);
	glDepthFunc(static_cast<GLenum>(previousDepthFunc));
	glDepthMask(previousDepthMask);
	if (cullingWasEnabled) {
		glEnable(GL_CULL_FACE);
	}

	glBindVertexArray(0);
	glUseProgram(0);
	glActiveTexture(GL_TEXTURE0);
	resetBindingCache();
}

void Renderer::renderShadows() {
	if (!passActive_) {
		throw std::logic_error("Renderer::renderShadows: no active render pass");
	}

	shadowMapReady_ = false;

	if (!shadowSubmitted_) {
		return;
	}

	const EngineRender::LightData* directionalLight = nullptr;

	for (const EngineRender::LightData& light : lights_) {
		if (light.type_ != EngineRender::LightType::Directional) {
			continue;
		}

		if (directionalLight) {
			throw std::runtime_error("Renderer::renderShadows: only one directional light is supported");
		}

		directionalLight = &light;
	}

	if (!directionalLight) {
		return;
	}

	const EngineMath::Vector3 forward = directionalLight->direction_.normalized();
	const EngineMath::Vector3 center = shadowSettings_.center_;
	const EngineMath::Vector3 eye = center - forward * shadowSettings_.lightDistance_;
	const EngineMath::Vector3 up = std::abs(forward.y_) > 0.99f
		? EngineMath::Vector3(0.0f, 0.0f, 1.0f)
		: EngineMath::Vector3(0.0f, 1.0f, 0.0f);

	const float extent = shadowSettings_.halfExtent_;
	const EngineMath::Matrix4 projection = EngineMath::Matrix4::orthographic(
		-extent, extent, -extent, extent, shadowSettings_.near_, shadowSettings_.far_
	);
	lightViewProjection_ = projection * EngineMath::Matrix4::lookAt(eye, center, up);

	getOrLoadShader("../Shaders/Shadow.vert", "../Shaders/Shadow.frag");
	const ShaderProgram& program = programRegistry_.at(makeShaderKey("../Shaders/Shadow.vert", "../Shaders/Shadow.frag"));

	GLenum error = glGetError();
	if (error != GL_NO_ERROR) {
		throw std::runtime_error("Renderer::renderShadows: existing OpenGL error: " + std::to_string(error));
	}

	if (shadowFramebuffer_ != 0 && shadowMapSize_ != shadowSettings_.mapSize_) {
		releaseShadowMap();
	}

	if (shadowFramebuffer_ == 0) {
		createShadowMap();
	}

	GLint previousDrawFramebuffer = 0;
	GLint previousReadFramebuffer = 0;
	GLint previousViewport[4] = {};
	GLint previousDepthFunction = 0;
	GLboolean previousDepthMask = GL_TRUE;

	glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousDrawFramebuffer);
	glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previousReadFramebuffer);
	glGetIntegerv(GL_VIEWPORT, previousViewport);
	glGetIntegerv(GL_DEPTH_FUNC, &previousDepthFunction);
	glGetBooleanv(GL_DEPTH_WRITEMASK, &previousDepthMask);

	const GLboolean depthWasEnabled = glIsEnabled(GL_DEPTH_TEST);
	const GLboolean cullingWasEnabled = glIsEnabled(GL_CULL_FACE);
	const GLboolean scissorWasEnabled = glIsEnabled(GL_SCISSOR_TEST);

	auto restoreState = [&] {
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(previousDrawFramebuffer));
		glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(previousReadFramebuffer));
		glViewport(previousViewport[0], previousViewport[1], previousViewport[2], previousViewport[3]);
		glDepthFunc(static_cast<GLenum>(previousDepthFunction));
		glDepthMask(previousDepthMask);

		if (depthWasEnabled) {
			glEnable(GL_DEPTH_TEST);
		}
		else {
			glDisable(GL_DEPTH_TEST);
		}

		if (cullingWasEnabled) {
			glEnable(GL_CULL_FACE);
		}
		else {
			glDisable(GL_CULL_FACE);
		}

		if (scissorWasEnabled) {
			glEnable(GL_SCISSOR_TEST);
		}
		else {
			glDisable(GL_SCISSOR_TEST);
		}

		glBindVertexArray(0);
		glUseProgram(0);
		resetBindingCache();
		};

	try {
		glBindFramebuffer(GL_FRAMEBUFFER, shadowFramebuffer_);
		glViewport(0, 0, shadowMapSize_, shadowMapSize_);
		glDisable(GL_SCISSOR_TEST);
		glDisable(GL_CULL_FACE);
		glEnable(GL_DEPTH_TEST);
		glDepthFunc(GL_LESS);
		glDepthMask(GL_TRUE);

		const GLfloat clearDepth = 1.0f;
		glClearBufferfv(GL_DEPTH, 0, &clearDepth);

		glUseProgram(program.id_);
		glUniformMatrix4fv(program.viewProjLocation_, 1, GL_FALSE, lightViewProjection_.data());

		for (const DrawCommand& command : drawQueue_) {
			if (command.mode_ != DrawMode::Solid) {
				continue;
			}

			const EngineRender::GPUMesh& mesh = *command.mesh_;

			if (mesh.vao_ == 0 || mesh.faceIndexBuffer_ == 0 || mesh.faceIndexCount_ <= 0) {
				continue;
			}

			glUniformMatrix4fv(program.modelLocation_, 1, GL_FALSE, command.model_.data());
			glBindVertexArray(mesh.vao_);
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.faceIndexBuffer_);
			glDrawElements(GL_TRIANGLES, mesh.faceIndexCount_, GL_UNSIGNED_INT, nullptr);
		}

		error = glGetError();
		if (error != GL_NO_ERROR) {
			throw std::runtime_error("Renderer::renderShadows: OpenGL error: " + std::to_string(error));
		}
	}
	catch (...) {
		restoreState();
		throw;
	}

	restoreState();
	error = glGetError();
	if (error != GL_NO_ERROR) {
		throw std::runtime_error("Renderer::renderShadows: OpenGL error while restoring state: " + std::to_string(error));
	}

	shadowMapReady_ = true;
}

void Renderer::createShadowMap() {
	if (shadowFramebuffer_ != 0 || shadowDepthTexture_ != 0) {
		throw std::logic_error("Renderer::createShadowMap: shadow map already created");
	}

	GLenum error = glGetError();
	if (error != GL_NO_ERROR) {
		throw std::runtime_error("Renderer::createShadowMap: existing OpenGL error: " + std::to_string(error));
	}

	const int size = shadowSettings_.mapSize_;
	GLint maxTextureSize = 0;
	GLint maxViewportSize[2] = {};

	glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTextureSize);
	glGetIntegerv(GL_MAX_VIEWPORT_DIMS, maxViewportSize);

	error = glGetError();
	if (error != GL_NO_ERROR) {
		throw std::runtime_error("Renderer::createShadowMap: failed to query limits: " + std::to_string(error));
	}

	if (size <= 0 || size > maxTextureSize || size > maxViewportSize[0] || size > maxViewportSize[1]) {
		throw std::invalid_argument("Renderer::createShadowMap: map size exceeds OpenGL limits or is not positive");
	}

	GLint previousTexture = 0;
	GLint previousActiveTexture = GL_TEXTURE0;
	GLint previousDrawFramebuffer = 0;
	GLint previousReadFramebuffer = 0;

	glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActiveTexture);
	glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousDrawFramebuffer);
	glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previousReadFramebuffer);
	glActiveTexture(GL_TEXTURE0);
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);

	auto restoreBindings = [&] {
		glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture));
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(previousDrawFramebuffer));
		glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(previousReadFramebuffer));
		glActiveTexture(static_cast<GLenum>(previousActiveTexture));
		};

	GLuint texture = 0;
	GLuint framebuffer = 0;

	glGenTextures(1, &texture);
	glGenFramebuffers(1, &framebuffer);

	error = glGetError();
	if (error != GL_NO_ERROR || texture == 0 || framebuffer == 0) {
		if (texture != 0) {
			glDeleteTextures(1, &texture);
		}
		if (framebuffer != 0) {
			glDeleteFramebuffers(1, &framebuffer);
		}

		restoreBindings();
		throw std::runtime_error("Renderer::createShadowMap: failed to create resources; OpenGL error: " + std::to_string(error));
	}

	glBindTexture(GL_TEXTURE_2D, texture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, size, size, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);

	const GLfloat borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

	glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, texture, 0);
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);

	const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
	error = glGetError();

	restoreBindings();
	const GLenum restoreError = glGetError();

	if (error != GL_NO_ERROR || restoreError != GL_NO_ERROR || status != GL_FRAMEBUFFER_COMPLETE) {
		glDeleteTextures(1, &texture);
		glDeleteFramebuffers(1, &framebuffer);

		throw std::runtime_error(
			"Renderer::createShadowMap: setup failed; framebuffer status: " + std::to_string(status) +
			", OpenGL errors: " + std::to_string(error) + ", " + std::to_string(restoreError)
		);
	}

	shadowDepthTexture_ = texture;
	shadowFramebuffer_ = framebuffer;
	shadowMapSize_ = size;
}

void Renderer::releaseShadowMap() {
	if (shadowFramebuffer_ != 0) {
		glDeleteFramebuffers(1, &shadowFramebuffer_);
		shadowFramebuffer_ = 0;
	}

	if (shadowDepthTexture_ != 0) {
		glDeleteTextures(1, &shadowDepthTexture_);
		shadowDepthTexture_ = 0;
	}

	shadowMapSize_ = 0;
}

void Renderer::uploadLights(const ShaderProgram& program) const {
	const bool hasDirectionalLights = program.directionalLightCountLocation_ != -1;
	const bool hasPointLights = program.pointLightCountLocation_ != -1;
	const bool hasSpotLights = program.spotLightCountLocation_ != -1;

	if (!hasDirectionalLights && !hasPointLights && !hasSpotLights) {
		return;
	}

	int directionalLightCount = 0;
	int pointLightCount = 0;
	int spotLightCount = 0;

	for (const EngineRender::LightData& light : lights_) {
		if (light.type_ == EngineRender::LightType::Directional) {
			++directionalLightCount;
		}
		else if (light.type_ == EngineRender::LightType::Point) {
			++pointLightCount;
		}
		else if (light.type_ == EngineRender::LightType::Spot) {
			++spotLightCount;
		}
	}

	if (hasDirectionalLights && directionalLightCount > maxDirectionalLights_) {
		throw std::runtime_error("Renderer::uploadLights: directional light count exceeds shader capacity");
	}
	if (hasPointLights && pointLightCount > maxPointLights_) {
		throw std::runtime_error("Renderer::uploadLights: point light count exceeds shader capacity");
	}
	if (hasSpotLights && spotLightCount > maxSpotLights_) {
		throw std::runtime_error("Renderer::uploadLights: spotlight count exceeds shader capacity");
	}

	int directionalIndex = 0;
	int pointIndex = 0;
	int spotIndex = 0;

	for (const EngineRender::LightData& light : lights_) {
		if (hasDirectionalLights && light.type_ == EngineRender::LightType::Directional) {
			const auto& locations = program.directionalLightLocations_[directionalIndex++];

			glUniform3f(locations.direction_, light.direction_.x_, light.direction_.y_, light.direction_.z_);
			glUniform3f(locations.color_, light.color_.r_, light.color_.g_, light.color_.b_);
			glUniform1f(locations.intensity_, light.intensity_);
		}
		else if (hasPointLights && light.type_ == EngineRender::LightType::Point) {
			const auto& locations = program.pointLightLocations_[pointIndex++];

			glUniform3f(locations.position_, light.position_.x_, light.position_.y_, light.position_.z_);
			glUniform3f(locations.color_, light.color_.r_, light.color_.g_, light.color_.b_);
			glUniform1f(locations.intensity_, light.intensity_);
			glUniform1f(locations.range_, light.range_);
		}
		else if (hasSpotLights && light.type_ == EngineRender::LightType::Spot) {
			const auto& locations = program.spotLightLocations_[spotIndex++];

			glUniform3f(locations.position_, light.position_.x_, light.position_.y_, light.position_.z_);
			glUniform3f(locations.direction_, light.direction_.x_, light.direction_.y_, light.direction_.z_);
			glUniform3f(locations.color_, light.color_.r_, light.color_.g_, light.color_.b_);
			glUniform1f(locations.intensity_, light.intensity_);
			glUniform1f(locations.range_, light.range_);
			glUniform1f(locations.innerConeCos_, light.innerConeCos_);
			glUniform1f(locations.outerConeCos_, light.outerConeCos_);
		}
	}

	if (hasDirectionalLights) {
		glUniform1i(program.directionalLightCountLocation_, directionalLightCount);
	}
	if (hasPointLights) {
		glUniform1i(program.pointLightCountLocation_, pointLightCount);
	}
	if (hasSpotLights) {
		glUniform1i(program.spotLightCountLocation_, spotLightCount);
	}
}

void Renderer::uploadShadow(const ShaderProgram& program) const {
	if (program.hasShadowMapLocation_ != -1) {
		glUniform1i(program.hasShadowMapLocation_, shadowMapReady_ ? GL_TRUE : GL_FALSE);
	}

	if (program.lightViewProjectionLocation_ != -1) {
		glUniformMatrix4fv(program.lightViewProjectionLocation_, 1, GL_FALSE, lightViewProjection_.data());
	}

	if (program.shadowSlopeBiasLocation_ != -1) {
		glUniform1f(program.shadowSlopeBiasLocation_, shadowSettings_.slopeBias_);
	}

	if (program.shadowMinBiasLocation_ != -1) {
		glUniform1f(program.shadowMinBiasLocation_, shadowSettings_.minBias_);
	}

	if (program.shadowMapLocation_ != -1) {
		glUniform1i(program.shadowMapLocation_, 5);

		glActiveTexture(GL_TEXTURE5);
		glBindTexture(GL_TEXTURE_2D, shadowMapReady_ ? shadowDepthTexture_ : 0);
		glBindSampler(5, 0);
		glActiveTexture(GL_TEXTURE0);
	}
}

void Renderer::submitCubeMap(const EngineRender::CubeMapData& cubeMap) {
	if (!passActive_) {
		throw std::logic_error("Renderer::submitCubeMap: no active render pass");
	}

	cubeMaps_.push_back(cubeMap);
}

GLuint Renderer::getOrCreateSampler(GLenum wrapS, GLenum wrapT) const {
	auto validWrap = [](GLenum wrap) {
		return wrap == GL_REPEAT || wrap == GL_MIRRORED_REPEAT || wrap == GL_CLAMP_TO_EDGE;
		};

	if (!validWrap(wrapS) || !validWrap(wrapT)) {
		throw std::invalid_argument("Renderer::getOrCreateSampler: unsupported wrap mode");
	}

	const auto key = std::make_pair(wrapS, wrapT);
	auto it = samplerRegistry_.find(key);
	if (it != samplerRegistry_.end()) {
		return it->second;
	}

	GLint extensionCount = 0;
	glGetIntegerv(GL_NUM_EXTENSIONS, &extensionCount);

	bool supportsAnisotropy = false;
	for (GLint i = 0; i < extensionCount; ++i) {
		const char* extension = reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS, static_cast<GLuint>(i)));
		if (!extension) {
			throw std::runtime_error("Renderer::getOrCreateSampler: failed to query extension");
		}

		if (std::strcmp(extension, "GL_EXT_texture_filter_anisotropic") == 0 ||
			std::strcmp(extension, "GL_ARB_texture_filter_anisotropic") == 0) {
			supportsAnisotropy = true;
			break;
		}
	}

	GLuint sampler = 0;
	glGenSamplers(1, &sampler);

	if (sampler == 0) {
		throw std::runtime_error("Renderer::getOrCreateSampler: failed to create sampler");
	}

	glSamplerParameteri(sampler, GL_TEXTURE_WRAP_S, wrapS);
	glSamplerParameteri(sampler, GL_TEXTURE_WRAP_T, wrapT);
	glSamplerParameteri(sampler, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glSamplerParameteri(sampler, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	if (supportsAnisotropy) {
		constexpr GLenum textureMaxAnisotropy = 0x84FE;
		constexpr GLenum maxTextureMaxAnisotropy = 0x84FF;

		GLfloat maximumAnisotropy = 1.0f;
		glGetFloatv(maxTextureMaxAnisotropy, &maximumAnisotropy);

		const GLfloat anisotropy = maximumAnisotropy < 8.0f ? maximumAnisotropy : 8.0f;
		glSamplerParameterf(sampler, textureMaxAnisotropy, anisotropy);
	}

	try {
		samplerRegistry_.emplace(key, sampler);
	}
	catch (...) {
		glDeleteSamplers(1, &sampler);
		throw;
	}

	return sampler;
}

void Renderer::clear() {
	drawQueue_.clear();
	skyboxTexture_ = 0;

	glUseProgram(0);
	glBindSampler(0, 0);

	releaseShadowMap();

	for (const auto& entry : programRegistry_) {
		glDeleteProgram(entry.second.id_);
	}
	programRegistry_.clear();

	for (const auto& entry : samplerRegistry_) {
		glDeleteSamplers(1, &entry.second);
	}
	samplerRegistry_.clear();

	resetBindingCache();
	passCamera_ = nullptr;
	passActive_ = false;
	shadowMapReady_ = false;
}

void Renderer::submitLight(const EngineRender::LightData& light) {
	if (!passActive_) {
		throw std::logic_error("Renderer::submitLight: no active render pass");
	}

	lights_.push_back(light);
}

GLuint Renderer::findNearestCubeMap(const EngineMath::Matrix4& model) const {
	const float* matrix = model.data();
	const EngineMath::Vector3 position(matrix[12], matrix[13], matrix[14]);

	GLuint nearestTexture = 0;
	float nearestDistanceSquared = 0.0f;

	for (const EngineRender::CubeMapData& cubeMap : cubeMaps_) {
		const EngineMath::Vector3 offset = cubeMap.position_ - position;
		const float distanceSquared = offset.lengthSquared();

		if (nearestTexture == 0 || distanceSquared < nearestDistanceSquared) {
			nearestTexture = cubeMap.textureID_;
			nearestDistanceSquared = distanceSquared;
		}
	}

	return nearestTexture;
}