#include "SoundManager.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include <sndfile/sndfile.h>

namespace {
	void checkAudioError(const char* message) {
		ALenum error = alGetError();
		if (error != AL_NO_ERROR) {
			throw std::runtime_error(std::string(message) + std::to_string(error));
		}
	}
}

SoundManager::SoundManager() {
	device_ = alcOpenDevice(nullptr);
	if (!device_) {
		throw std::runtime_error("SoundManager::SoundManager : Failed to open the default audio device");
	}

	context_ = alcCreateContext(device_, nullptr);
	if (!context_) {
		alcCloseDevice(device_);
		device_ = nullptr;
		throw std::runtime_error("SoundManager::SoundManager : Failed to create an audio context");
	}

	if (!alcMakeContextCurrent(context_)) {
		alcDestroyContext(context_);
		alcCloseDevice(device_);
		context_ = nullptr;
		device_ = nullptr;
		throw std::runtime_error("SoundManager::SoundManager : Failed to make the audio context current");
	}
}

SoundManager::~SoundManager() {
	clear();

	if (alcGetCurrentContext() == context_) {
		alcMakeContextCurrent(nullptr);
	}

	alcDestroyContext(context_);
	alcCloseDevice(device_);
}

bool SoundManager::loadSound(const std::string& filepath, const std::string& key) {
	const std::string& soundKey = key.empty() ? filepath : key;

	auto existing = soundBuffers_.find(soundKey);
	if (existing != soundBuffers_.end()) {
		return true;
	}

	SF_INFO info{};
	SNDFILE* file = sf_open(filepath.c_str(), SFM_READ, &info);

	if (!file) {
		std::cerr << "SoundManager::loadSound : Failed to open " << filepath << ": " << sf_strerror(nullptr) << std::endl;
		return false;
	}

	if ((info.channels != 1 && info.channels != 2) || info.frames <= 0) {
		std::cerr << "SoundManager::loadSound : Expected non-empty mono or stereo audio: " << filepath << std::endl;
		sf_close(file);
		return false;
	}

	// Temporary limit: 32 million 16-bit samples (64 MiB).
	constexpr sf_count_t maxSamples = 32 * 1024 * 1024;
	if (info.frames > maxSamples / info.channels) {
		std::cerr << "SoundManager::loadSound : Audio exceeds the memory limit: " << filepath << std::endl;
		sf_close(file);
		return false;
	}

	std::vector<short> samples(
		static_cast<size_t>(info.frames * info.channels)
	);

	sf_count_t totalFramesRead = 0;
	while (totalFramesRead < info.frames) {
		sf_count_t framesRead = sf_readf_short(
			file,
			samples.data() + totalFramesRead * info.channels,
			info.frames - totalFramesRead
		);

		if (framesRead == 0) {
			break;
		}
		totalFramesRead += framesRead;
	}

	if (sf_error(file) != SF_ERR_NO_ERROR) {
		std::cerr << "SoundManager::loadSound : Failed to decode " << filepath << ": " << sf_strerror(file) << std::endl;
		sf_close(file);
		return false;
	}

	if (totalFramesRead == 0 || info.samplerate <= 0) {
		std::cerr << "SoundManager::loadSound : No valid audio samples to upload: " << filepath << std::endl;
		sf_close(file);
		return false;
	}

	ALenum error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::loadSound : Existing OpenAL error: " << error << std::endl;
		sf_close(file);
		return false;
	}

	ALuint buffer = 0;
	alGenBuffers(1, &buffer);

	error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::loadSound : Failed to create buffer for " << filepath << ": " << error << std::endl;
		sf_close(file);
		return false;
	}

	ALenum format = info.channels == 1 ? AL_FORMAT_MONO16 : AL_FORMAT_STEREO16;

	ALsizei byteCount = static_cast<ALsizei>(totalFramesRead * info.channels * sizeof(short));

	alBufferData(buffer, format, samples.data(), byteCount, info.samplerate);

	error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::loadSound : Failed to fill buffer for " << filepath << ": " << error << std::endl;
		alDeleteBuffers(1, &buffer);
		sf_close(file);
		return false;
	}

	sf_close(file);

	try {
		soundBuffers_.emplace(soundKey, buffer);
	}
	catch (...) {
		alDeleteBuffers(1, &buffer);
		throw;
	}

	std::cout << "SoundManager::loadSound : Loaded sound " << filepath << " with key " << soundKey << std::endl;
	return true;
}

void SoundManager::unloadSound(const std::string& key) {
	auto it = soundBuffers_.find(key);
	if (it == soundBuffers_.end()) {
		std::cout << "SoundManager::unloadSound : No sound in key " << key << " to unload." << std::endl;
		return;
	}

	ALenum error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::unloadSound : Existing OpenAL error: " << error << std::endl;
		return;
	}

	const ALuint buffer = it->second;

	if (musicSource_ != 0) {
		ALint sourceBuffer = 0;
		alGetSourcei(musicSource_, AL_BUFFER, &sourceBuffer);

		error = alGetError();
		if (error != AL_NO_ERROR) {
			std::cerr << "SoundManager::unloadSound : Failed to query music source: " << error << std::endl;
			return;
		}

		if (static_cast<ALuint>(sourceBuffer) == buffer) {
			if (!discardSource(musicSource_)) {
				return;
			}
			musicSource_ = 0;
		}
	}

	for (size_t i = 0; i < soundSources_.size();) {
		const ALuint source = soundSources_[i];
		ALint sourceBuffer = 0;
		alGetSourcei(source, AL_BUFFER, &sourceBuffer);

		error = alGetError();
		if (error != AL_NO_ERROR) {
			std::cerr << "SoundManager::unloadSound : Failed to query sound source: " << error << std::endl;
			return;
		}

		if (static_cast<ALuint>(sourceBuffer) == buffer) {
			if (!discardSource(source)) {
				return;
			}
		}
		else {
			++i;
		}
	}

	alDeleteBuffers(1, &buffer);
	error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::unloadSound : Failed to delete buffer for " << key << ": " << error << std::endl;
		return;
	}

	soundBuffers_.erase(it);
}

bool SoundManager::setMusicTrack(const std::string& key) {
	auto it = soundBuffers_.find(key);
	if (it == soundBuffers_.end()) {
		std::cerr << "SoundManager::setMusicTrack : No sound registered with key " << key << std::endl;
		return false;
	}

	ALenum error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::setMusicTrack : Existing OpenAL error: " << error << std::endl;
		return false;
	}

	ALuint source = 0;
	alGenSources(1, &source);

	error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::setMusicTrack : Failed to create source: " << error << std::endl;
		return false;
	}

	ALuint buffer = it->second;
	alSourcei(source, AL_BUFFER, static_cast<ALint>(buffer));
	alSourcei(source, AL_LOOPING, AL_TRUE);
	alSourcei(source, AL_SOURCE_RELATIVE, AL_TRUE);
	alSourcef(source, AL_ROLLOFF_FACTOR, 0.0f);
	alSourcef(source, AL_GAIN, musicVolume_);

	error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::setMusicTrack : Failed to configure source: " << error << std::endl;
		discardSource(source);
		return false;
	}

	if (musicSource_ != 0) {
		if (!discardSource(musicSource_)) {
			discardSource(source);
			return false;
		}
		musicSource_ = 0;
	}

	musicSource_ = source;

	if (musicPaused_) {
		return true;
	}

	alSourcePlay(musicSource_);

	error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::setMusicTrack : Failed to play " << key << ": " << error << std::endl;
		if (discardSource(musicSource_)) {
			musicSource_ = 0;
		}
		return false;
	}

	return true;
}

void SoundManager::toggleMusic() {
	if (musicSource_ != 0) {
		checkAudioError("SoundManager::toggleMusic : Existing OpenAL error: ");

		if (musicPaused_) {
			alSourcePlay(musicSource_);
		}
		else {
			alSourcePause(musicSource_);
		}

		checkAudioError("SoundManager::toggleMusic : Failed to toggle music: ");
	}

	musicPaused_ = !musicPaused_;
}

void SoundManager::setMusicVolume(float volume) {
	if (!std::isfinite(volume) || volume < 0.0f || volume > 1.0f) {
		throw std::invalid_argument("SoundManager::setMusicVolume : Volume must be between 0 and 1");
	}

	if (musicSource_ != 0) {
		checkAudioError("SoundManager::setMusicVolume : Existing OpenAL error: ");

		alSourcef(musicSource_, AL_GAIN, volume);

		checkAudioError("SoundManager::setMusicVolume : Failed to set volume: ");
	}

	musicVolume_ = volume;
}

bool SoundManager::playSoundGlobal(const std::string& key, float volume) {
	if (volume < 0.0f || volume > 1.0f) {
		throw std::invalid_argument("Sound volume must be between 0 and 1");
	}

	auto it = soundBuffers_.find(key);
	if (it == soundBuffers_.end()) {
		std::cerr << "SoundManager::playSoundGlobal : No sound registered with key " << key << std::endl;
		return false;
	}

	if (!reclaimStoppedSources()) {
		return false;
	}

	ALenum error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::playSoundGlobal : Existing OpenAL error: " << error << std::endl;
		return false;
	}

	ALuint source = 0;
	alGenSources(1, &source);

	error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::playSoundGlobal : Failed to create source: " << error << std::endl;
		return false;
	}

	try {
		sourceVolumes_.emplace(source, volume);
		soundSources_.push_back(source);
	}
	catch (...) {
		discardSource(source);
		throw;
	}

	ALuint buffer = it->second;
	alSourcei(source, AL_BUFFER, static_cast<ALint>(buffer));
	alSourcei(source, AL_SOURCE_RELATIVE, AL_TRUE);
	alSourcef(source, AL_ROLLOFF_FACTOR, 0.0f);
	alSourcef(source, AL_GAIN, soundsVolume_ * volume);

	error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::playSoundGlobal : Failed to configure source: " << error << std::endl;
		discardSource(source);
		return false;
	}

	if (soundsPaused_) {
		return true;
	}

	alSourcePlay(source);

	error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::playSoundGlobal : Failed to play " << key << ": " << error << std::endl;
		discardSource(source);
		return false;
	}

	return true;
}

bool SoundManager::playSoundAt(const std::string& key, const EngineMath::Vector3& position, float volume) {
	if (volume < 0.0f || volume > 1.0f) {
		throw std::invalid_argument("Sound volume must be between 0 and 1");
	}

	auto it = soundBuffers_.find(key);
	if (it == soundBuffers_.end()) {
		std::cerr << "SoundManager::playSoundAt : No sound registered with key " << key << std::endl;
		return false;
	}

	if (!reclaimStoppedSources()) {
		return false;
	}

	ALenum error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::playSoundAt : Existing OpenAL error: " << error << std::endl;
		return false;
	}

	ALuint buffer = it->second;
	ALint channels = 0;
	alGetBufferi(buffer, AL_CHANNELS, &channels);

	error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::playSoundAt : Failed to inspect buffer: " << error << std::endl;
		return false;
	}

	if (channels != 1) {
		std::cerr << "SoundManager::playSoundAt : Positional sound must be mono: " << key << std::endl;
		return false;
	}

	ALuint source = 0;
	alGenSources(1, &source);

	error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::playSoundAt : Failed to create source: " << error << std::endl;
		return false;
	}

	try {
		sourceVolumes_.emplace(source, volume);
		soundSources_.push_back(source);
	}
	catch (...) {
		discardSource(source);
		throw;
	}

	alSourcei(source, AL_BUFFER, static_cast<ALint>(buffer));
	alSourcei(source, AL_SOURCE_RELATIVE, AL_FALSE);
	alSource3f(source, AL_POSITION, position.x_, position.y_, position.z_);
	alSourcef(source, AL_REFERENCE_DISTANCE, referenceDistance_);
	alSourcef(source, AL_ROLLOFF_FACTOR, 1.0f);
	alSourcef(source, AL_GAIN, soundsVolume_ * volume);

	error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::playSoundAt : Failed to configure source: " << error << std::endl;
		discardSource(source);
		return false;
	}

	if (soundsPaused_) {
		return true;
	}

	alSourcePlay(source);

	error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::playSoundAt : Failed to play " << key << ": " << error << std::endl;
		discardSource(source);
		return false;
	}

	return true;
}

bool SoundManager::playStereoSoundAt(const std::string& key, const EngineMath::Vector3& position, float volume) {
	if (!std::isfinite(volume) || volume < 0.0f || volume > 1.0f) {
		throw std::invalid_argument("Sound volume must be between 0 and 1");
	}

	auto it = soundBuffers_.find(key);
	if (it == soundBuffers_.end()) {
		std::cerr << "SoundManager::playStereoSoundAt : No sound registered with key " << key << std::endl;
		return false;
	}

	if (!reclaimStoppedSources()) {
		return false;
	}

	ALenum error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::playStereoSoundAt : Existing OpenAL error: " << error << std::endl;
		return false;
	}

	ALuint buffer = it->second;
	ALint channels = 0;
	alGetBufferi(buffer, AL_CHANNELS, &channels);

	error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::playStereoSoundAt : Failed to inspect buffer: " << error << std::endl;
		return false;
	}

	if (channels != 2) {
		std::cerr << "SoundManager::playStereoSoundAt : Sound must be stereo: " << key << std::endl;
		return false;
	}

	ALuint source = 0;
	alGenSources(1, &source);

	error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::playStereoSoundAt : Failed to create source: " << error << std::endl;
		return false;
	}

	try {
		sourceVolumes_.emplace(source, volume);
		soundSources_.push_back(source);
		stereoSourcePositions_.emplace(source, position);
	}
	catch (...) {
		discardSource(source);
		throw;
	}

	alSourcei(source, AL_BUFFER, static_cast<ALint>(buffer));
	alSourcei(source, AL_SOURCE_RELATIVE, AL_TRUE);
	alSourcef(source, AL_ROLLOFF_FACTOR, 0.0f);

	error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::playStereoSoundAt : Failed to configure source: " << error << std::endl;
		discardSource(source);
		return false;
	}

	if (!updateStereoSourceGain(source, position)) {
		discardSource(source);
		return false;
	}

	if (soundsPaused_) {
		return true;
	}

	alSourcePlay(source);

	error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::playStereoSoundAt : Failed to play " << key << ": " << error << std::endl;
		discardSource(source);
		return false;
	}

	return true;
}

void SoundManager::toggleSounds() {
	checkAudioError("SoundManager::toggleSounds : Existing OpenAL error: ");

	std::vector<ALuint> sourcesToChange;

	for (ALuint source : soundSources_) {
		ALint state = 0;
		alGetSourcei(source, AL_SOURCE_STATE, &state);

		checkAudioError("SoundManager::toggleSounds : Failed to query source: ");

		if (!soundsPaused_ && state == AL_PLAYING) {
			sourcesToChange.push_back(source);
		}
		else if (soundsPaused_ && (state == AL_PAUSED || state == AL_INITIAL)) {
			sourcesToChange.push_back(source);
		}
	}

	if (!sourcesToChange.empty()) {
		ALsizei count = static_cast<ALsizei>(sourcesToChange.size());

		if (soundsPaused_) {
			alSourcePlayv(count, sourcesToChange.data());
		}
		else {
			alSourcePausev(count, sourcesToChange.data());
		}

		checkAudioError("SoundManager::toggleSounds : Failed to toggle sources: ");
	}

	soundsPaused_ = !soundsPaused_;
}

void SoundManager::setSoundsVolume(float volume) {
	if (!std::isfinite(volume) || volume < 0.0f || volume > 1.0f) {
		throw std::invalid_argument("SoundManager::setSoundsVolume : Volume must be between 0 and 1");
	}

	checkAudioError("SoundManager::setSoundsVolume : Existing OpenAL error: ");

	soundsVolume_ = volume;
	bool updated = true;

	for (ALuint source : soundSources_) {
		auto stereo = stereoSourcePositions_.find(source);

		if (stereo != stereoSourcePositions_.end()) {
			if (!updateStereoSourceGain(source, stereo->second)) {
				updated = false;
			}
			continue;
		}

		alSourcef(source, AL_GAIN, soundsVolume_ * sourceVolumes_.at(source));

		ALenum error = alGetError();
		if (error != AL_NO_ERROR) {
			std::cerr << "SoundManager::setSoundsVolume : Failed to set source volume: " << error << std::endl;
			updated = false;
		}
	}

	if (!updated) {
		throw std::runtime_error("SoundManager::setSoundsVolume : Failed to update one or more sources");
	}
}

void SoundManager::setListenerPosition(const EngineMath::Vector3& position) {
	checkAudioError("SoundManager::setListenerPosition : Existing OpenAL error: ");

	alListener3f(AL_POSITION, position.x_, position.y_, position.z_);

	checkAudioError("SoundManager::setListenerPosition : Failed to set position: ");

	bool updated = true;
	for (const auto& entry : stereoSourcePositions_) {
		if (!updateStereoSourceGain(entry.first, entry.second)) {
			updated = false;
		}
	}

	if (!updated) {
		throw std::runtime_error("SoundManager::setListenerPosition : Failed to update one or more stereo sources");
	}
}

void SoundManager::setListenerOrientation(const EngineMath::Vector3& forward, const EngineMath::Vector3& up) {
	checkAudioError("SoundManager::setListenerOrientation : Existing OpenAL error: ");

	const ALfloat orientation[] = {
		forward.x_, forward.y_, forward.z_,
		up.x_, up.y_, up.z_
	};

	alListenerfv(AL_ORIENTATION, orientation);

	checkAudioError("SoundManager::setListenerOrientation : Failed to set orientation: ");
}

bool SoundManager::updateStereoSourceGain(ALuint source, const EngineMath::Vector3& position) {
	ALenum error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::updateStereoSourceGain : Existing OpenAL error: " << error << std::endl;
		return false;
	}

	ALfloat listenerX = 0.0f;
	ALfloat listenerY = 0.0f;
	ALfloat listenerZ = 0.0f;
	alGetListener3f(AL_POSITION, &listenerX, &listenerY, &listenerZ);

	error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::updateStereoSourceGain : Failed to read listener position: " << error << std::endl;
		return false;
	}

	double distance = std::hypot(
		static_cast<double>(position.x_) - listenerX,
		static_cast<double>(position.y_) - listenerY,
		static_cast<double>(position.z_) - listenerZ
	);

	if (!std::isfinite(distance)) {
		std::cerr << "SoundManager::updateStereoSourceGain : Invalid distance" << std::endl;
		return false;
	}

	double clampedDistance = std::max(static_cast<double>(referenceDistance_), distance);
	ALfloat gain = static_cast<ALfloat>(
		soundsVolume_ * sourceVolumes_.at(source) * referenceDistance_ / clampedDistance
		);

	alSourcef(source, AL_GAIN, gain);

	error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::updateStereoSourceGain : Failed to set gain: " << error << std::endl;
		return false;
	}

	return true;
}

bool SoundManager::discardSource(ALuint source) {
	alDeleteSources(1, &source);

	ALenum error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::discardSource : Failed to delete source: " << error << std::endl;
		return false;
	}

	stereoSourcePositions_.erase(source);
	sourceVolumes_.erase(source);

	auto it = std::find(soundSources_.begin(), soundSources_.end(), source);
	if (it != soundSources_.end()) {
		soundSources_.erase(it);
	}

	return true;
}

bool SoundManager::reclaimStoppedSources() {
	ALenum error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::reclaimStoppedSources : Existing OpenAL error: " << error << std::endl;
		return false;
	}

	for (auto it = soundSources_.begin(); it != soundSources_.end();) {
		ALint state = 0;
		alGetSourcei(*it, AL_SOURCE_STATE, &state);

		error = alGetError();
		if (error != AL_NO_ERROR) {
			std::cerr << "SoundManager::reclaimStoppedSources : Failed to query source: " << error << std::endl;
			return false;
		}

		if (state != AL_STOPPED) {
			++it;
			continue;
		}

		ALuint source = *it;
		alDeleteSources(1, &source);

		error = alGetError();
		if (error != AL_NO_ERROR) {
			std::cerr << "SoundManager::reclaimStoppedSources : Failed to delete source: " << error << std::endl;
			return false;
		}

		stereoSourcePositions_.erase(source);
		sourceVolumes_.erase(source);
		it = soundSources_.erase(it);
	}

	return true;
}

void SoundManager::clear() {
	ALenum error = alGetError();
	if (error != AL_NO_ERROR) {
		std::cerr << "SoundManager::clear : Existing OpenAL error: " << error << std::endl;
		return;
	}

	if (musicSource_ != 0) {
		if (!discardSource(musicSource_)) {
			std::cerr << "SoundManager::clear : Cannot clear music source" << std::endl;
			return;
		}
		musicSource_ = 0;
	}

	for (auto it = soundSources_.begin(); it != soundSources_.end();) {
		ALuint source = *it;
		alDeleteSources(1, &source);

		error = alGetError();
		if (error != AL_NO_ERROR) {
			std::cerr << "SoundManager::clear : Failed to delete source: " << error << std::endl;
			++it;
		}
		else {
			stereoSourcePositions_.erase(source);
			sourceVolumes_.erase(source);
			it = soundSources_.erase(it);
		}
	}

	if (!soundSources_.empty()) {
		std::cerr << "SoundManager::clear : Cannot clear buffers while sources remain" << std::endl;
		return;
	}

	for (auto it = soundBuffers_.begin(); it != soundBuffers_.end();) {
		ALuint buffer = it->second;
		alDeleteBuffers(1, &buffer);

		error = alGetError();
		if (error != AL_NO_ERROR) {
			std::cerr << "SoundManager::clear : Failed to delete buffer for " << it->first << ": " << error << std::endl;
			++it;
		}
		else {
			it = soundBuffers_.erase(it);
		}
	}
}