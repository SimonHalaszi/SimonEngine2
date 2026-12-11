#include "RobotScene.hpp"

#include <cmath>
#include <iostream>
#include <memory>
#include <utility>
#include <vector>
#include <filesystem>

#include "Engine.hpp"
#include "Renderer.hpp"

#include "InputManager.hpp"
#include "SoundManager.hpp"

#include "MaterialRegistry.hpp"
#include "TextureRegistry.hpp"

// Specific Objects
#include "ArcballCamera.hpp"
#include "AxisDisplay.hpp"
#include "CameraMan.hpp"
#include "Cone.hpp"
#include "CubeMap.hpp"
#include "Cylinder.hpp"
#include "DirectionalLight.hpp"
#include "Edge.hpp"
#include "Ellipsoid.hpp"
#include "ObjMesh.hpp"
#include "PathedParent.hpp"
#include "Plane.hpp"
#include "PointLight.hpp"
#include "RectangularPrism.hpp"
#include "Robot.hpp"
#include "SpotLight.hpp"
#include "Skybox.hpp"

namespace {
    std::vector<EngineMath::Vector3> buildCirclePath(const EngineMath::Vector3& pos, int pointCount, float radius) {
        std::vector<EngineMath::Vector3> positions;
        positions.reserve(pointCount);

        for (int i = 0; i < pointCount; ++i) {
            const float angle = 2.0f * EngineMath::PI * i / pointCount;
            positions.emplace_back(radius * std::cos(angle), pos.y_, radius * std::sin(angle));
        }

        return positions;
    }

    std::vector<EngineMath::Vector3> buildLinePath(const EngineMath::Vector3& pos1, const EngineMath::Vector3& pos2) {
        std::vector<EngineMath::Vector3> positions;
        positions.reserve(2);

        positions.emplace_back(pos1);
        positions.emplace_back(pos2);

        return positions;
    }

    void loadSceneTextures() {
        const std::vector<std::string> paths = {
            "../Assets/Textures/test2.png",
            "../Assets/Textures/test.png",
            "../Assets/Textures/mossyBrick.png",
            "../Assets/Textures/mossyBrickNormal.png",
            "../Assets/Textures/mossyBrickRoughness.png",
            "../Assets/Textures/ice.png",
            "../Assets/Textures/iceNormal.png",
            "../Assets/Textures/iceRoughness.png",
            "../Assets/Textures/metal.png",
            "../Assets/Textures/metalNormal.png",
            "../Assets/Textures/metalRoughness.png",
            "../Assets/Textures/metalMetalness.png",
            "../Assets/Textures/skin.png",
            "../Assets/Textures/skinNormal.png",
            "../Assets/Textures/skinRoughness.png",
            "../Assets/Textures/fabric.png",
            "../Assets/Textures/fabricNormal.png",
            "../Assets/Textures/fabricRoughness.png",
            "../Assets/Textures/pants.png",
            "../Assets/Textures/pantsNormal.png",
            "../Assets/Textures/pantsRoughness.png"
        };

        for (const std::string& path : paths) {
            TextureRegistry::getInstance().loadTexture(path, std::filesystem::path(path).stem().string());
        }
    }

    void loadSceneShaders() {
        Renderer& renderer = Renderer::getInstance();

        renderer.loadShader("../Shaders/Basic.vert", "../Shaders/Color.frag", "basic");
        renderer.loadShader("../Shaders/Lit.vert", "../Shaders/Lit.frag", "lit");
        renderer.loadShader("../Shaders/Basic.vert", "../Shaders/Bounce.frag", "bounce");
        renderer.loadShader("../Shaders/Basic.vert", "../Shaders/Textured.frag", "textured");
    }
}

void RobotScene::init() {
    loadSceneTextures();
    loadSceneShaders();

    //setUpNightEnvironment();
    setUpBaseEnvironment();
    //setUpCloudyEnvironment();


    MaterialRegistry::getInstance().registerMaterial("green", EngineRender::Material(EngineUtil::ColorRGB(0, 255, 0)));
    addRootObject(std::make_unique<PathedParent>(
        std::make_unique<PointLight>(
            EngineMath::Transform(
                EngineMath::Vector3(0.0f, 0.0f, 0.0f),
                EngineMath::Quaternion::identity(),
                EngineMath::Vector3(1.0f, 1.0f, 1.0f)
            ),
            EngineUtil::ColorRGB(0, 255, 0),
            5.0f,
            11.0f
        ),
        buildLinePath(EngineMath::Vector3(-12.0f, 2.5f, -23.5f), EngineMath::Vector3(12.0f, 7.5f, -23.5f)),
        5.0f,
        MaterialRegistry::getInstance().getMaterial("green")
    ));

    MaterialRegistry::getInstance().registerMaterial("blue", EngineRender::Material(EngineUtil::ColorRGB(0, 0, 255)));
    addRootObject(std::make_unique<PathedParent>(
        std::make_unique<SpotLight>(
            EngineMath::Transform(
                EngineMath::Vector3(0.0f, 0.0f, 0.0f),
                EngineMath::Quaternion::identity(),
                EngineMath::Vector3(1.0f, 1.0f, 1.0f)
            ),
            EngineUtil::ColorRGB(0, 0, 255),
            5.0f,
            14.0f,
            26.0f,
            42.0f
        ),
        buildLinePath(EngineMath::Vector3(12.0f, 2.5f, -23.5f), EngineMath::Vector3(-12.0f, 7.5f, -23.5f)),
        5.0f,
        MaterialRegistry::getInstance().getMaterial("blue")
    ));

    MaterialRegistry::getInstance().registerMaterial(
        "testTextureGray", 
        EngineRender::Material(
            EngineUtil::ColorRGB(255, 255, 255),
            1.0f,
            0.0f,
            "lit",
            "test2",
            {},
            {},
            {},
            50.0f,
            50.0f
        )
    );
    addRootObject(std::make_unique<Plane>(
        EngineMath::Transform(
            EngineMath::Vector3(0.0f, 0.0f, 0.0f),
            EngineMath::Quaternion::identity(),
            EngineMath::Vector3(100.0f, 1.0f, 100.0f)
        ),
        MaterialRegistry::getInstance().getMaterial("testTextureGray"),
        4
    ));

    MaterialRegistry::getInstance().registerMaterial(
        "testTextureLit",
        EngineRender::Material(
            EngineUtil::ColorRGB(255, 255, 255),
            1.0f,
            0.0f,
            "lit",
            "test"
        )
    );
    buildDemo(
        EngineMath::Transform(
            EngineMath::Vector3(-9.0f, 2.5f, -25.5f),
            EngineMath::Quaternion::identity(),
            EngineMath::Vector3(2.0f, 2.0f, 2.0f)
        ),
        MaterialRegistry::getInstance().getMaterial("testTextureLit")
    );


    MaterialRegistry::getInstance().registerMaterial(
        "testNormal",
        EngineRender::Material(
            EngineUtil::ColorRGB(255, 255, 255),
            1.0f,
            1.0f,
            "lit",
            "mossyBrick",
            "mossyBrickNormal",
            "mossyBrickRoughness"
        )
    );
    buildDemo(
        EngineMath::Transform(
            EngineMath::Vector3(-9.0f, 5.0f, -25.5f),
            EngineMath::Quaternion::identity(),
            EngineMath::Vector3(2.0f, 2.0f, 2.0f)
        ),
        MaterialRegistry::getInstance().getMaterial("testNormal")
    );

    MaterialRegistry::getInstance().registerMaterial(
        "testNormalRoughness",
        EngineRender::Material(
            EngineUtil::ColorRGB(255, 255, 255),
            1.0f,
            0.0f,
            "lit",
            "ice",
            "iceNormal",
            "iceRoughness"
        )
    );
    buildDemo(
        EngineMath::Transform(
            EngineMath::Vector3(-9.0f, 7.5f, -25.5f),
            EngineMath::Quaternion::identity(),
            EngineMath::Vector3(2.0f, 2.0f, 2.0f)
        ),
        MaterialRegistry::getInstance().getMaterial("testNormalRoughness")
    );

    MaterialRegistry::getInstance().registerMaterial(
        "testNormalMetalness",
        EngineRender::Material(
            EngineUtil::ColorRGB(255, 255, 255),
            1.0f,
            1.0f,
            "lit",
            "metal",
            "metalNormal",
            "metalRoughness",
            "metalMetalness"
        )
    );
    buildDemo(
        EngineMath::Transform(
            EngineMath::Vector3(-9.0f, 10.0f, -25.5f),
            EngineMath::Quaternion::identity(),
            EngineMath::Vector3(2.0f, 2.0f, 2.0f)
        ),
        MaterialRegistry::getInstance().getMaterial("testNormalMetalness")
    );

    MaterialRegistry::getInstance().getOrRegisterMaterial(
        "testShader",
        EngineRender::Material(
            EngineUtil::ColorRGB(100, 140, 220),
            0.5f,
            0.0f,
            "bounce"
        )
    );
    buildDemo(
        EngineMath::Transform(
            EngineMath::Vector3(-9.0f, 12.5f, -25.5f),
            EngineMath::Quaternion::identity(),
            EngineMath::Vector3(2.0f, 2.0f, 2.0f)
        ),
        MaterialRegistry::getInstance().getMaterial("testShader")
    );

    MaterialRegistry::getInstance().getOrRegisterMaterial(
        "testTextureUnlit",
        EngineRender::Material(
            EngineUtil::ColorRGB(255, 255, 255),
            0.5f,
            0.0f,
            "textured",
            "test"
        )
    );
    buildDemo(
        EngineMath::Transform(
            EngineMath::Vector3(-9.0f, 15.0f, -25.5f),
            EngineMath::Quaternion::identity(),
            EngineMath::Vector3(2.0f, 2.0f, 2.0f)
        ),
        MaterialRegistry::getInstance().getMaterial("testTextureUnlit")
    );

    MaterialRegistry::getInstance().registerMaterial(
        "skin",
        EngineRender::Material(
            EngineUtil::ColorRGB(255, 255, 255),
            1.0f,
            0.0f,
            "lit",
            "skin",
            "skinNormal",
            "skinRoughness"
        )
    );
    MaterialRegistry::getInstance().registerMaterial(
        "shirt",
        EngineRender::Material(
            EngineUtil::ColorRGB(255, 255, 255),
            1.0f,
            0.0f,
            "lit",
            "fabric",
            "fabricNormal",
            "fabricRoughness"
        )
    );
    MaterialRegistry::getInstance().registerMaterial(
        "pants",
        EngineRender::Material(
            EngineUtil::ColorRGB(255, 255, 255),
            1.0f,
            0.0f,
            "lit",
            "pants",
            "pantsNormal",
            "pantsRoughness"
        )
    );
    const EngineRender::Material* red = MaterialRegistry::getInstance().registerMaterial("red", EngineRender::Material(EngineUtil::ColorRGB(255, 0, 0)));
    std::unique_ptr<PathedParent> robotPather = std::make_unique<PathedParent>(
        std::make_unique<Robot>(
            EngineMath::Transform(
                EngineMath::Vector3(0.0f, 0.0f, 0.0f),
                EngineMath::Quaternion::identity(),
                EngineMath::Vector3(1.0f, 1.0f, 1.0f)
            ),
            MaterialRegistry::getInstance().getMaterial("skin"),
            MaterialRegistry::getInstance().getMaterial("shirt"),
            MaterialRegistry::getInstance().getMaterial("pants")
        ),
        std::vector<EngineMath::Vector3>(),
        5.0f,
        MaterialRegistry::getInstance().getMaterial("red")
    );
    robotPather_ = robotPather.get();
    addRootObject(std::move(robotPather));
    changePath();

    addRootObject(std::make_unique<AxisDisplay>());

    //addRootObject(std::make_unique<CameraMan>(
    //    EngineMath::Transform(
    //        EngineMath::Vector3(0.0f, 3.5f, 5.0f),
    //        EngineMath::Quaternion::identity(),
    //        EngineMath::Vector3(1.0f, 1.0f, 1.0f)
    //    )
    //));

    addRootObject(std::make_unique<ArcballCamera>(EngineMath::Vector3(0.0f, 0.0f, 0.0f), 10.0f));

    SoundManager::getInstance().loadSound("../Assets/Sounds/test.wav");
    SoundManager::getInstance().setMusicTrack("../Assets/Sounds/test.wav");

    std::cout << "\n"
    << "Asset Credits:\n"
        << "\tAll material assets come from ambientCG\n"
        << "\tAll cubemap assets come from ambientCG\n";
    
    std::cout << "\n"
    << "Controls:\n"
        << "\tGeneral:\n"
            << "\t\t1: Show primitive mesh as wires\n"
            << "\t\t2: Show primitive mesh as solids\n"
            << "\t\t3: Toggle axis display\n"
            << "\t\t4: Show paths for pathed objects\n"
            << "\t\tQ: Toggle skybox\n"
            << "\t\tW: Toggle cubemap\n"
            << "\t\tS: Toggle movement of pathed objects\n"
            << "\t\tR: Reset pathed objects\n"
            << "\t\tP: Cycle robots paths\n"
            << "\t\tA: Toggle robot animation\n"
            << "\t\t0: Print FPS\n"
            << "\t\tESC: Quit\n"
        << "\tCamera:\n"
            << "\t\tArrow Keys: Move around\n"
            << "\t\tLeft Click + Drag: Rotate around target\n"
            << "\t\tRight Click + Drag: Zoom into target\n"
            << "\t\tShift Click + Left Click + Drag: Shift over target\n";

    std::cout << std::endl;
}

void RobotScene::update() {
    if (InputManager::getInstance().isPressed(27)) {
        Engine::getInstance().safeExit();
    }
    if (InputManager::getInstance().isPressed('0')) {
        std::cout << "FPS: " << Engine::getInstance().getFPS() << std::endl;
    }
    if (InputManager::getInstance().isPressed('p')) {
        changePath();
    }
    if (InputManager::getInstance().isPressed('q')) {
        skybox_->toggleActive();
    }
    if (InputManager::getInstance().isPressed('w')) {
        cubemap_->toggleActive();
    }
}

void RobotScene::draw() const {

}

void RobotScene::deInit() {
    robotPather_ = nullptr;
}

void RobotScene::buildDemo(EngineMath::Transform transform, const EngineRender::Material* material) {
    addRootObject(std::make_unique<Edge>(
        transform,
        material
    ));

    transform.position_.x_ += 3.0f;

    addRootObject(std::make_unique<Cone>(
        transform,
        material,
        16
    ));

    transform.position_.x_ += 3.0f;

    addRootObject(std::make_unique<Cylinder>(
        transform,
        material,
        16
    ));

    transform.position_.x_ += 3.0f;

    addRootObject(std::make_unique<Ellipsoid>(
        transform,
        material,
        16,
        16
    ));

    transform.position_.x_ += 3.0f;

    addRootObject(std::make_unique<RectangularPrism>(
        transform,
        material
    ));

    transform.position_.x_ += 3.0f;
    transform.scale_.y_ = 1.0f;
    transform.rotation_ = EngineMath::Quaternion::fromAxisAngle(EngineMath::Vector3(1.0f, 0.0f, 0.0f), EngineMath::degreesToRadians(45.0f));

    addRootObject(std::make_unique<Plane>(
        transform,
        material,
        4
    ));

    transform.position_.x_ += 3.0f;
    transform.scale_ = EngineMath::Vector3(0.5f, 0.5f, 0.5f);
    transform.rotation_ = EngineMath::Quaternion::identity();

    addRootObject(std::make_unique<ObjMesh>(
        transform,
        material,
        "../Assets/Objs/house.obj"
    ));
}

void RobotScene::changePath() {
    PathedParent* obj = dynamic_cast<PathedParent*>(robotPather_);

    constexpr int totalOptions = 2;
    
    if (obj) {
        if (pathOption_ == 0) {
            obj->setPositionsVector(buildCirclePath(EngineMath::Vector3(0.0f, 2.5f, 0.0f), 32, 5.0f));
        }
        if (pathOption_ == 1) {
            obj->setPositionsVector(buildLinePath(EngineMath::Vector3(0.0f, 2.5f, 0.0f), EngineMath::Vector3(5.0f, 2.5f, 15.0f)));
        }
    }

    pathOption_ = (pathOption_ + 1) % totalOptions;
}

void RobotScene::setUpNightEnvironment() {
    std::string skyBoxName = "../Assets/Textures/CubeMaps/Night/CubeMap.exr";

    GLuint cubeMapID = TextureRegistry::getInstance().loadCubeMap(skyBoxName, 0.0f, 0.1f);

    std::unique_ptr<Object> cubemap = std::make_unique<CubeMap>(EngineMath::Transform(), cubeMapID);
    cubemap_ = cubemap.get();
    addRootObject(std::move(cubemap));

    addRootObject(std::make_unique<Skybox>(cubeMapID));

    setAmbientColor(EngineUtil::ColorRGB(15, 15, 15));
    setAmbientIntensity(2.0f);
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
}

void RobotScene::setUpCloudyEnvironment() {
    std::string skyBoxName = "../Assets/Textures/CubeMaps/Cloudy/CubeMap.exr";

    GLuint cubeMapID = TextureRegistry::getInstance().loadCubeMap(skyBoxName, 270.0f);

    std::unique_ptr<Object> cubemap = std::make_unique<CubeMap>(EngineMath::Transform(), cubeMapID);
    cubemap_ = cubemap.get();
    addRootObject(std::move(cubemap));

    addRootObject(std::make_unique<Skybox>(cubeMapID));

    setAmbientColor(EngineUtil::ColorRGB(170, 160, 150));
    setAmbientIntensity(0.05f);

    addRootObject(std::make_unique<DirectionalLight>(
        EngineMath::Transform(
            EngineMath::Vector3(0.0f, 0.0f, 0.0f),
            EngineMath::Quaternion::fromXYZ(EngineMath::degreesToRadians(-20.0f), 0.0f, 0.0f),
            EngineMath::Vector3(1.0f, 1.0f, 1.0f)
        ),
        EngineUtil::ColorRGB(200, 200, 200),
        4.0f
    ));
}