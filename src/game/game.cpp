#include <glad/glad.h>
#include <string>

#include "game/game.h"
#include "engine/profilers/profile_scope.h"
#include "engine/scene.h"
#include "engine/systems/collision_system.h"
#include "game/perlin.h"
#include "game/scripts/player_controller.h"
#include "game/scripts/spin_system.h"
#include "game/scripts/gravity_system.h"
#include "game/components/gravity.h"

#include "engine/engine.h"
#include "engine/asset_manager/widgets.h"
#include "engine/ui.h"

Terrain generateTerrain(int width, int height, float scale, float heightScale);
void loadAssets(AssetManager& assets);

Game::Game(Engine& engine)
    : engine(engine)
{}

void Game::init() {
    loadAssets(engine.assets);
    Scene& scene = engine.scene;
    UI& ui = engine.gameUi;
    // setupTerrain();
    setupPlayer();

    light.pos = glm::vec3(0.f, 3.f, 0.f);
    light.color = glm::vec3(1.f);

    Shader& sceneShader = engine.assets.getShader("scene");

    sceneShader.use();
    sceneShader.setVec3("lightPos", light.pos);
    sceneShader.setVec3("lightColor", light.color);

    scene.registerComponent<Gravity>();
    scene.registerSystem(std::make_unique<SpinSystem>());
    scene.registerSystem(std::make_unique<GravitySystem>());

    for (int i = 0; i < 500; i++) {
        Entity e = scene.create();
        Transform& t = scene.get<Transform>(e);
        t.position.y = 0.0f;
        t.position.z = static_cast<float>(-i) * 2.f;
        t.scale = {0.1f, 0.1f, 0.1f};
        Object& o = scene.add<Object>(e);
        o.model = &engine.assets.getModel("backpack");
        o.name = "ECS ENTITY";
        scene.addTag(e, scene.tagRegistry.intern("spin"));

        const Bounds& bounds = o.model->getBounds();
        Collider& collider = scene.add<Collider>(e);
        collider.colliderShape = ColliderShape::SPHERE;
        collider.sphereRadius = 0.5f * glm::length(bounds.size);
        collider.center = bounds.center;
    }

    Shader& texturedMatShader = engine.assets.getShader("textured_mat");
    texturedMatShader.use();
    texturedMatShader.setVec3("lightPos", light.pos);
    texturedMatShader.setVec3("lightColor", light.color);

    // --- Absolute positioning (always visible) ---
    fpsLabelId = ui.label(
            {0.f, 0.f},
            {0.f, 48.f},
            {1.f, 0.f, 0.f, 1.f},
            "hello");
    ui.get(fpsLabelId).style.inset.left = Length::px(50.f);
    ui.get(fpsLabelId).style.inset.top = Length::px(12.f);

    auto crosshairId = ui.rect(
            {0.f, 0.f},
            {10.f, 10.f},
            {1.f, 1.f, 1.f, 1.f},
            {5.f, 5.f, 5.f, 5.f});
    ui.get(crosshairId).transform.anchor = {0.5f, 0.5f};
    ui.get(crosshairId).style.inset.left = Length::percent(50.f);
    ui.get(crosshairId).style.inset.top = Length::percent(50.f);
}

void Game::setupTerrain() {
    world.width = 500;
    world.height = 500;
    world.scale = 0.05f;
    world.terrain = generateTerrain(world.width, world.height, world.scale, 0.4f);

    glGenVertexArrays(1, &planeVAO);
    glGenBuffers(1, &planeVBO);
    glGenBuffers(1, &planeEBO);

    glBindVertexArray(planeVAO);

    // vertices
    glBindBuffer(GL_ARRAY_BUFFER, planeVBO);
    glBufferData(GL_ARRAY_BUFFER,
                 world.terrain.vertices.size() * sizeof(float),
                 world.terrain.vertices.data(),
                 GL_DYNAMIC_DRAW);

    // indices
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, planeEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 world.terrain.indices.size() * sizeof(unsigned int),
                 world.terrain.indices.data(),
                 GL_STATIC_DRAW);

    // position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // normal
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}

void Game::setupPlayer() {
    Scene& scene = engine.scene;
    Entity e = scene.create();
    scene.add<Object>(e).name = "Player";
    scene.addTag(e, scene.tagRegistry.intern("player"));
    Object& o = scene.add<Object>(e);
    o.model = &engine.assets.getModel("backpack");
    Transform& transform = engine.scene.get<Transform>(e);
    transform.scale = {0.1f, 0.1f, 0.1f};
    Behaviours& ib = scene.add<Behaviours>(e);
    ib.entity = e;
    ib.addScript<PlayerController>(&this->world);
    ib.addComponent<Camera>();
    engine.activeCameraEntity = e;

    const Bounds& bounds = o.model->getBounds();
    Collider& collider = scene.add<Collider>(e);
    collider.colliderShape = ColliderShape::CAPSULE;
    collider.capsuleRadius = 0.5f * glm::length(bounds.size);
    collider.capsuleHeight = glm::length(bounds.size);
    collider.center = bounds.center;
}

Terrain generateTerrain(int width, int height, float scale, float heightScale) {
    Terrain t;

    float halfW = (width - 1) * scale * 0.5f;
    float halfH = (height - 1) * scale * 0.5f;

    // store heights temporarily for normal calculation
    std::vector<float> heights(width * height);

    auto idx = [&](int x, int z) {
        return z * width + x;
    };

    // 1) generate heightmap first
    for (int z = 0; z < height; z++) {
        for (int x = 0; x < width; x++) {

            float wx = x * scale - halfW;
            float wz = z * scale - halfH;

            heights[idx(x, z)] = noise2D(wx, wz) * heightScale;
        }
    }

    // clamp helper
    auto h = [&](int x, int z) {
        x = std::max(0, std::min(x, width - 1));
        z = std::max(0, std::min(z, height - 1));
        return heights[idx(x, z)];
    };

    // 2) build vertices + normals
    for (int z = 0; z < height; z++) {
        for (int x = 0; x < width; x++) {

            float wx = x * scale - halfW;
            float wz = z * scale - halfH;
            float y  = heights[idx(x, z)];

            // central difference normal
            float hl = h(x - 1, z);
            float hr = h(x + 1, z);
            float hd = h(x, z - 1);
            float hu = h(x, z + 1);

            glm::vec3 n;
            n.x = hl - hr;
            n.y = 2.0f;
            n.z = hd - hu;
            n = glm::normalize(n);

            t.vertices.push_back(wx);
            t.vertices.push_back(y);
            t.vertices.push_back(wz);

            t.vertices.push_back(n.x);
            t.vertices.push_back(n.y);
            t.vertices.push_back(n.z);
        }
    }

    // 3) indices unchanged
    for (int z = 0; z < height - 1; z++) {
        for (int x = 0; x < width - 1; x++) {

            int i0 = z * width + x;
            int i1 = i0 + 1;
            int i2 = (z + 1) * width + x;
            int i3 = i2 + 1;

            t.indices.push_back(i0);
            t.indices.push_back(i2);
            t.indices.push_back(i1);

            t.indices.push_back(i1);
            t.indices.push_back(i2);
            t.indices.push_back(i3);
        }
    }

    return t;
}

void Game::update() {
    PROFILE_SCOPE("Game::update");

    Input& input = engine.input;

    auto setPauseMenuVisible = [&](bool visible) {
        engine.gameUi.get(pauseMenuRootId).visible = visible;
    };

    // -------------------------
    // 1. ALWAYS RUN (control input)
    // -------------------------
    if (input.pressed(Action::Pause)) {
        if (engine.editor.isEditing()) {
            // Leave editor-tool control; stay paused so the game pause UI can show.
            engine.editor.exitEditMode();
        } else {
            engine.setPaused(!engine.isPaused());
        }
    }

    // Editor Edit mode owns the paused session without the in-game pause chrome.
    setPauseMenuVisible(engine.isPaused() && !engine.editor.isEditing());

    if (input.pressed(Action::ToggleScreen))
        engine.app.toggleWindow();

    // -------------------------
    // 3. UI (always runs)
    // -------------------------
    UIElement& e = engine.gameUi.get(fpsLabelId);
    if (auto* lbl = dynamic_cast<Label*>(e.widget.get())) {
        lbl->text = "FPS: " + std::to_string(engine.fps);
    }
    
    for (uint32_t idx : engine.scene.entitiesWith<Object>()) {
        if (!engine.scene.slots[idx].alive)
            continue;

        Entity e{idx, engine.scene.slots[idx].gen};
        engine.scene.get<Object>(e).debug = false;
    }
}

void Game::render(const glm::mat4& view, const glm::mat4& projection) {
    PROFILE_SCOPE("Game::render");

    glm::mat4 model = glm::mat4(1.0f);

    Shader& sceneShader = engine.assets.getShader("scene");
    sceneShader.use();
    sceneShader.setMat4("model", model);
    sceneShader.setMat4("view", view);
    sceneShader.setMat4("projection", projection);

    glBindVertexArray(planeVAO);
    glDrawElements(GL_TRIANGLES,
                   world.terrain.indices.size(),
                   GL_UNSIGNED_INT,
                   0);
    glBindVertexArray(0);
}

void loadAssets(AssetManager& assets) {
    assets.loadModels({
        // {"gltf_cube", "assets/gltf/gltf/cube/Cube.gltf", false}, // TODO: GLTF cube causes crash
        {"backpack", "assets/backpack/backpack.obj", true},
        {"car", "assets/car/car.obj", false},
        {"ar", "assets/ar/AssaultRifle_01.obj", false},
    });
    assets.flushLoads();
}
