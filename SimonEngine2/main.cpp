#include <iostream>

#include "Engine.hpp"
#include "SoundManager.hpp"

int main(int argc, char** argv) {
	glutInit(&argc, argv);

	Engine::getInstance().init();

	SoundManager::getInstance().setMusicTrack("../Assets/Sounds/test.wav");

	glutMainLoop();

	return 0;
}