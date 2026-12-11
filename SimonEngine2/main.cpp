#include <iostream>

#include "Engine.hpp"
#include "SoundManager.hpp"

int main(int argc, char** argv) {
	glutInit(&argc, argv);

	Engine::getInstance().init();

	glutMainLoop();

	return 0;
}