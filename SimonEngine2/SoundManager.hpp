#ifndef SOUND_MANAGER_HPP
#define SOUND_MANAGER_HPP

#include <string>
#include <unordered_map>
#include <vector>

#include <AL/al.h>
#include <AL/alc.h>

#include "EngineMath.hpp"

class SoundManager {
	public:
		static SoundManager& getInstance() {
			static SoundManager instance;
			return instance;
		}

		bool loadSound(const std::string& filepath, const std::string& key = {});
		void unloadSound(const std::string& key);

		bool setMusicTrack(const std::string& key);
		void toggleMusic();
		bool isMusicPaused() const { return musicPaused_; }

		void setMusicVolume(float volume);
		float getMusicVolume() const { return musicVolume_; }

		bool playSoundGlobal(const std::string& key, float volume = 1.0f);
		bool playSoundAt(const std::string& key, const EngineMath::Vector3& position, float volume = 1.0f);
		bool playStereoSoundAt(const std::string& key, const EngineMath::Vector3& position, float volume = 1.0f);

		void toggleSounds();
		bool areSoundsPaused() const { return soundsPaused_; }

		void setSoundsVolume(float volume);
		float getSoundsVolume() const { return soundsVolume_; }

		void setListenerPosition(const EngineMath::Vector3& position);
		void setListenerOrientation(const EngineMath::Vector3& forward, const EngineMath::Vector3& up);

		void clear();

		SoundManager(const SoundManager&) = delete;
		SoundManager& operator=(const SoundManager&) = delete;
		SoundManager(SoundManager&&) = delete;
		SoundManager& operator=(SoundManager&&) = delete;

	private:
		SoundManager();
		~SoundManager();

		bool reclaimStoppedSources();
		bool discardSource(ALuint source);
		bool updateStereoSourceGain(ALuint source, const EngineMath::Vector3& position);

		bool musicPaused_ = false;
		bool soundsPaused_ = false;

		float musicVolume_ = 1.0f;
		float soundsVolume_ = 1.0f;

		std::unordered_map<std::string, ALuint> soundBuffers_;

		ALuint musicSource_ = 0;
		std::vector<ALuint> soundSources_;
		std::unordered_map<ALuint, float> sourceVolumes_;
		std::unordered_map<ALuint, EngineMath::Vector3> stereoSourcePositions_;

		ALCdevice* device_ = nullptr;
		ALCcontext* context_ = nullptr;

		static constexpr float referenceDistance_ = 1.0f;
};

#endif