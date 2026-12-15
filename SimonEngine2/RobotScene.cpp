#include "RobotScene.hpp"

#include <cmath>
#include <iostream>
#include <memory>
#include <utility>
#include <vector>
#include <filesystem>
#include <random>

#include "Engine.hpp"
#include "Renderer.hpp"

#include "InputManager.hpp"
#include "SoundManager.hpp"

#include "MaterialRegistry.hpp"
#include "TextureRegistry.hpp"

// Specific Objects
#include "ArcballCamera.hpp"
#include "AxisDisplay.hpp"
#include "DualCamera.hpp"
#include "CubeMap.hpp"
#include "Cylinder.hpp"
#include "DirectionalLight.hpp"
#include "ObjMesh.hpp"
#include "PathedParent.hpp"
#include "Plane.hpp"
#include "Robot.hpp"
#include "Skybox.hpp"
#include "PineTree.hpp"

namespace {
    void loadSceneTextures() {
        // Add scene wide texture filepaths to here
        const std::vector<std::string> paths = {
            "../Assets/Textures/Test.png",
            "../Assets/Textures/PineTree/Bark/Bark.png",
            "../Assets/Textures/PineTree/Bark/BarkNormal.png",
            "../Assets/Textures/PineTree/Bark/BarkRoughness.png",
            "../Assets/Textures/PineTree/Leaves/Leaves.png",
            "../Assets/Textures/PineTree/Leaves/LeavesNormal.png",
            "../Assets/Textures/PineTree/Leaves/LeavesRoughness.png",
            "../Assets/Textures/Snow/Snow.png",
            "../Assets/Textures/Snow/SnowNormal.png",
            "../Assets/Textures/Snow/SnowRoughness.png",
            "../Assets/Textures/Robot/Skin/Skin.png",
            "../Assets/Textures/Robot/Skin/SkinNormal.png",
            "../Assets/Textures/Robot/Skin/SkinRoughness.png",
            "../Assets/Textures/Robot/Shirt/Shirt.png",
            "../Assets/Textures/Robot/Shirt/ShirtNormal.png",
            "../Assets/Textures/Robot/Shirt/ShirtRoughness.png",
            "../Assets/Textures/Robot/Pants/Pants.png",
            "../Assets/Textures/Robot/Pants/PantsNormal.png",
            "../Assets/Textures/Robot/Pants/PantsRoughness.png"
        };

        TextureRegistry& textureRegistry = TextureRegistry::getInstance();
        for (const std::string& path : paths) {
            textureRegistry.loadTexture(path, std::filesystem::path(path).stem().string());
        }
    }

    void loadSceneShaders() {
        Renderer& renderer = Renderer::getInstance();

        // Load custom shaders
        //renderer.loadShader("../Shaders/Custom.vert", "../Shaders/Custom.frag", "Custom");
    }

    void registerSceneMaterials() {
        MaterialRegistry& materialRegistry = MaterialRegistry::getInstance();

        // Test Material
        materialRegistry.registerMaterial(
            "Test",
            EngineRender::Material(
                EngineUtil::ColorRGB(255, 255, 255),
                1.0f,
                0.0f,
                "Lit",
                "Test",
                {},
                {},
                {},
                1.0f,
                1.0f
            )
        );
        // Floor Material
        materialRegistry.registerMaterial(
            "Floor",
            EngineRender::Material(
                EngineUtil::ColorRGB(255, 255, 255),
                1.0f,
                0.0f,
                "Lit",
                "Snow",
                "SnowNormal",
                "SnowRoughness",
                {},
                50.0f,
                50.0f
            )
        );
        materialRegistry.registerMaterial(
            "Bark",
            EngineRender::Material(
                EngineUtil::ColorRGB(255, 255, 255),
                1.0f,
                0.0f,
                "Lit",
                "Bark",
                "BarkNormal",
                "BarkRoughness",
                {},
                1.0f,
                1.0f
            )
        );
        materialRegistry.registerMaterial(
            "Leaves",
            EngineRender::Material(
                EngineUtil::ColorRGB(255, 255, 255),
                1.0f,
                0.0f,
                "Lit",
                "Leaves",
                "LeavesNormal",
                "LeavesRoughness",
                {},
                1.0f,
                1.0f
            )
        );
        materialRegistry.registerMaterial(
            "Snow",
            EngineRender::Material(
                EngineUtil::ColorRGB(255, 255, 255),
                1.0f,
                0.0f,
                "Lit",
                "Snow",
                "SnowNormal",
                "SnowRoughness",
                {},
                1.0f,
                1.0f
            )
        );
        materialRegistry.registerMaterial(
            "Skin",
            EngineRender::Material(
                EngineUtil::ColorRGB(255, 255, 255),
                1.0f,
                0.0f,
                "Lit",
                "Skin",
                "SkinNormal",
                "SkinRoughness",
                {},
                1.0f,
                1.0f
            )
        );
        materialRegistry.registerMaterial(
            "Shirt",
            EngineRender::Material(
                EngineUtil::ColorRGB(255, 255, 255),
                1.0f,
                0.0f,
                "Lit",
                "Shirt",
                "ShirtNormal",
                "ShirtRoughness",
                {},
                1.0f,
                1.0f
            )
        );
        materialRegistry.registerMaterial(
            "Pants",
            EngineRender::Material(
                EngineUtil::ColorRGB(255, 255, 255),
                1.0f,
                0.0f,
                "Lit",
                "Pants",
                "PantsNormal",
                "PantsRoughness",
                {},
                1.0f,
                1.0f
            )
        );
    }
}

void RobotScene::init() {
    loadSceneTextures();
    loadSceneShaders();
    registerSceneMaterials();

    setUpBaseEnvironment();

    addRootObject(std::make_unique<Plane>(
        EngineMath::Transform(
            EngineMath::Vector3(0.0f, 0.0f, 0.0f),
            EngineMath::Quaternion::identity(),
            EngineMath::Vector3(100.0f, 1.0f, 100.0f)
        ),
        MaterialRegistry::getInstance().getMaterial("Floor"),
        4
    ));

    buildForest();

    const EngineRender::Material* red = MaterialRegistry::getInstance().registerMaterial("Red", EngineRender::Material(EngineUtil::ColorRGB(255, 0, 0)));
    std::unique_ptr<PathedParent> robotPather = std::make_unique<PathedParent>(
        std::make_unique<Robot>(
            EngineMath::Transform(
                EngineMath::Vector3(0.0f, 0.0f, 0.0f),
                EngineMath::Quaternion::identity(),
                EngineMath::Vector3(1.0f, 1.0f, 1.0f)
            ),
            MaterialRegistry::getInstance().getMaterial("Skin"),
            MaterialRegistry::getInstance().getMaterial("Shirt"),
            MaterialRegistry::getInstance().getMaterial("Pants")
        ),
        std::vector<EngineMath::Vector3>(),
        5.0f,
        MaterialRegistry::getInstance().getMaterial("Red")
    );
    robotPather_ = robotPather.get();
    addRootObject(std::move(robotPather));
    buildRandomPath();

    addRootObject(std::make_unique<AxisDisplay>());

    //addRootObject(std::make_unique<ArcballCamera>(EngineMath::Vector3(0.0f, 0.0f, 0.0f), 10.0f));
    addRootObject(std::make_unique<DualCamera>());

    SoundManager& soundManager = SoundManager::getInstance();

    soundManager.loadSound("../Assets/Sounds/LastChristmas.mp3", "Music");
    soundManager.setMusicTrack("Music");
    soundManager.setMusicVolume(0.5f);

    std::cout << "\n"
    << "Asset Credits:\n"
        << "\tSong: Last Christmas by Wham!\n"
        << "\tSound: freesound_community on Freesound\n"
        << "\tMaterials: From ambientCG\n"
        << "\tCubemaps: From ambientCG\n"
        << "\t3D Models: Yours truly\n";
    
    std::cout << "\n"
    << "Controls:\n"
        << "\tGeneral:\n"
            << "\t\t1: Toggle between rendering meshes as solids or wires\n"
            << "\t\t2: Toggle axis display\n"
            << "\t\t3: Show paths for pathed objects\n"
            << "\t\t0: Print FPS\n"
            << "\t\tQ: Toggle skybox\n"
            << "\t\tW: Toggle cubemap\n"
            << "\t\tE: Toggle shadow\n"
            << "\t\tR: Reset pathed objects\n"
            << "\t\tI: Control corner viewport camera\n"
            << "\t\tO: Control outer viewport camera\n"
            << "\t\tP: Generate new robot path\n"
            << "\t\tA: Toggle robot animation\n"
            << "\t\tS: Toggle movement of pathed objects\n"
            << "\t\tM: Pause music (Will help you hear footsteps)\n"
            << "\t\tESC: Quit\n"
        << "\tCamera:\n"
            << "\t\tArrow Keys: Move around while controlling corner viewport camera\n"
            << "\t\tLeft Click + Drag: Rotate camera\n";

    std::cout << std::endl;
}

void RobotScene::update() {
    InputManager& inputs = InputManager::getInstance();

    if (inputs.isPressed(27)) {
        Engine::getInstance().safeExit();
    }
    if (inputs.isPressed('0')) {
        std::cout << "FPS: " << Engine::getInstance().getFPS() << std::endl;
    }
    if (inputs.isPressed('p')) {
        buildRandomPath();
    }
    if (inputs.isPressed('q')) {
        skybox_->toggleActive();
    }
    if (inputs.isPressed('w')) {
        cubemap_->toggleActive();
    }
    if (inputs.isPressed('e')) {
        shadow_->toggleActive();
    }
    if (inputs.isPressed('m')) {
        SoundManager::getInstance().toggleMusic();
    }
}

void RobotScene::draw() const {

}

void RobotScene::deInit() {
    robotPather_ = nullptr;
    robotPather_ = nullptr;
    cubemap_ = nullptr;
    shadow_ = nullptr;
}

void RobotScene::buildForest() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> randomPos(12.50f, 45.0f);
    std::bernoulli_distribution randomSign(0.5);
    std::uniform_real_distribution<float> randomRotation(0.0f, 360.0f);

    constexpr int numTrees = 20;
    for (int i = 0; i < numTrees; ++i) {
        float signX = randomSign(gen) ? 1.0f : -1.0f;
        float signZ = randomSign(gen) ? 1.0f : -1.0f;

        float valueX = randomPos(gen) * signX;
        float valueZ = randomPos(gen) * signZ;


        EngineMath::Transform transform;
        transform.position_ = { valueX, 0.0f, valueZ };
        transform.rotation_ = EngineMath::Quaternion::fromAxisAngle(EngineMath::Vector3(0.0f, 1.0f, 0.0f), EngineMath::degreesToRadians(randomRotation(gen)));
        transform.scale_ = { 2.0f, 2.0f, 2.0f };

        addRootObject(std::make_unique<PineTree>(
            transform,
            MaterialRegistry::getInstance().getMaterial("Bark"),
            MaterialRegistry::getInstance().getMaterial("Leaves"),
            MaterialRegistry::getInstance().getMaterial("Snow")
        ));
    }
}

void RobotScene::buildRandomPath() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> randomPos(-12.50f, 12.50f);

    constexpr int pointCount = 15;
    std::vector<EngineMath::Vector3> positions;
    positions.reserve(pointCount);


    for (int i = 0; i < pointCount; ++i) {
        float valueX = randomPos(gen);
        float valueZ = randomPos(gen);

        positions.emplace_back(valueX, 2.5f, valueZ);
    }

    PathedParent* obj = dynamic_cast<PathedParent*>(robotPather_);
    if (obj) {
        obj->setPositionsVector(positions);
    }
}

void RobotScene::setUpBaseEnvironment() {
    std::string skyBoxName = "../Assets/Textures/CubeMaps/Base/CubeMap.exr";

    GLuint cubeMapID = TextureRegistry::getInstance().loadCubeMap(skyBoxName, 270.0f, 0.6f);

    std::unique_ptr<Object> cubemap = std::make_unique<CubeMap>(EngineMath::Transform(), cubeMapID);
    cubemap_ = cubemap.get();
    addRootObject(std::move(cubemap));

    addRootObject(std::make_unique<Skybox>(cubeMapID));

    setAmbientColor(EngineUtil::ColorRGB(150, 167, 180));
    setAmbientIntensity(0.25f);

    addRootObject(std::make_unique<DirectionalLight>(
        EngineMath::Transform(
            EngineMath::Vector3(0.0f, 0.0f, 0.0f),
            EngineMath::Quaternion::fromXYZ(EngineMath::degreesToRadians(-20.0f), 0.0f, 0.0f),
            EngineMath::Vector3(1.0f, 1.0f, 1.0f)
        ),
        EngineUtil::ColorRGB(150, 167, 180),
        2.0f
    ));

    EngineRender::ShadowSettings shadowSettings;
    shadowSettings.halfExtent_ = 50.0f;
    shadowSettings.mapSize_ = 16384;

    std::unique_ptr<Object> shadow = std::make_unique<Shadow>(shadowSettings);
    shadow_ = shadow.get();
    addRootObject(std::move(shadow));
}
