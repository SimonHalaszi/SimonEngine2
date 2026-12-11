#ifndef TEXTURE_REGISTRY_HPP
#define TEXTURE_REGISTRY_HPP

#include <map>
#include <string>
#include <tuple>
#include <unordered_map>

#include "GraphicsAPI.hpp"

class TextureRegistry {
	public:
		static TextureRegistry& getInstance() {
			static TextureRegistry instance;
			return instance;
		}

		GLuint loadTexture(const std::string& filepath, const std::string& key = {});
		GLuint getTexture(const std::string& key) const;
		GLuint getOrLoadTexture(const std::string& filepath, const std::string& key = {});
		void unloadTexture(const std::string& key);

		GLuint loadCubeMap(const std::string& exrFilepath, float rotationDegrees = 0.0f, float exposure = 1.0f, const std::string& key = {});
		GLuint getCubeMap(const std::string& key, float rotationDegrees = 0.0f, float exposure = 1.0f) const;
		GLuint getOrLoadCubeMap(const std::string& exrFilepath, float rotationDegrees = 0.0f, float exposure = 1.0f, const std::string& key = {});
		void unloadCubeMap(const std::string& key, float rotationDegrees = 0.0f, float exposure = 1.0f);

		void clear();

		TextureRegistry(const TextureRegistry&) = delete;
		TextureRegistry& operator=(const TextureRegistry&) = delete;
		TextureRegistry(const TextureRegistry&&) = delete;
		TextureRegistry& operator=(const TextureRegistry&&) = delete;

	private:
		TextureRegistry() {}

		~TextureRegistry();

		std::unordered_map<std::string, GLuint> textureMap_;
		std::map<std::tuple<std::string, float, float>, GLuint> cubeMapMap_;
};

#endif