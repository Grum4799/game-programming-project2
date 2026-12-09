#include "Engine.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iostream>
#include "BodyComponent.h"
#include "ComponentFactory.h"
#include "Input.h"
#include "Sounds.h"
#include "Textures.h"

int Engine::width = 0, Engine::height = 0;
float Engine::dt = 0;
int Engine::targetFps = 60;
SDL_Renderer* Engine::renderer = nullptr;
View Engine::view;
b2World* Engine::world = nullptr;
float Engine::levelWidth = 0;
SDL_Window* Engine::window = nullptr;
bool Engine::running = false;
std::vector<std::unique_ptr<GameObject>> Engine::objects;
std::vector<std::unique_ptr<GameObject>> Engine::pending;
json Engine::prefabs;
int Engine::collected = 0, Engine::required = 0, Engine::lives = 0;
bool Engine::won = false;
std::string Engine::currentLevel, Engine::nextLevel, Engine::levelName, Engine::requestedLevel, Engine::title;
SDL_Color Engine::background{20, 24, 36, 255};

static const char* SAVE_FILE = "save.json";

class ContactListener : public b2ContactListener {
public:
    struct Event { GameObject* a; GameObject* b; bool begin; };
    std::vector<Event> events;

    void BeginContact(b2Contact* contact) override { record(contact, true); }
    void EndContact(b2Contact* contact) override { record(contact, false); }

private:
    void record(b2Contact* contact, bool begin) {
        GameObject* a = BodyComponent::objectOf(contact->GetFixtureA()->GetBody());
        GameObject* b = BodyComponent::objectOf(contact->GetFixtureB()->GetBody());
        if (a && b) events.push_back({a, b, begin});
    }
};

static ContactListener contactListener;

bool Engine::init(const char* t, int w, int h) {
    width = w; height = h;
    view = View(w / 2.0f, h / 2.0f, float(w), float(h));
    if (SDL_Init(SDL_INIT_VIDEO) < 0) { SDL_Log("SDL_Init: %s", SDL_GetError()); return false; }
    window = SDL_CreateWindow(t, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, 0);
    renderer = window ? SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED) : nullptr;
    if (!renderer) { SDL_Log("Window/renderer: %s", SDL_GetError()); return false; }
    world = new b2World(b2Vec2(0.0f, 1800.0f / PPM));
    world->SetContactListener(&contactListener);
    running = true;
    return true;
}

void Engine::run() {
    const double freq = double(SDL_GetPerformanceFrequency());
    Uint64 last = SDL_GetPerformanceCounter();
    while (running) {
        Uint64 frameStart = SDL_GetPerformanceCounter();
        dt = std::min(float((frameStart - last) / freq), 1.0f / 30.0f);
        last = frameStart;

        Input::beginFrame();
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT || (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE)) running = false;
            if (e.type == SDL_KEYDOWN && !e.key.repeat && e.key.keysym.sym >= SDLK_1 && e.key.keysym.sym <= SDLK_4)
                requestLevel("assets/level" + std::to_string(e.key.keysym.sym - SDLK_0) + ".json");
            Input::processEvent(e);
        }

        update();
        render();

        if (targetFps > 0) {
            double frameTime = 1.0 / targetFps;
            double elapsed = (SDL_GetPerformanceCounter() - frameStart) / freq;
            if (elapsed < frameTime) SDL_Delay(Uint32((frameTime - elapsed) * 1000.0));
        }
    }
    objects.clear();
    pending.clear();
    delete world;
    world = nullptr;
    Textures::clear();
    Sounds::clear();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

void Engine::update() {
    for (size_t i = 0; i < objects.size(); ++i) objects[i]->update();
    stepPhysics();

    for (auto& p : pending) objects.push_back(std::move(p));
    pending.clear();
    objects.erase(std::remove_if(objects.begin(), objects.end(),
                                 [](const std::unique_ptr<GameObject>& o) { return !o->alive; }),
                  objects.end());

    if (!requestedLevel.empty()) {
        std::string path = requestedLevel;
        requestedLevel.clear();
        loadLevel(path);
    }

    updateView();

    std::string t = won ? "Power Runner | POWER RESTORED - you win!"
                        : "Power Runner | " + levelName + " | Lives: " + std::to_string(lives) +
                          " | Power: " + std::to_string(collected) + "/" + std::to_string(required);
    if (t != title) { title = t; SDL_SetWindowTitle(window, t.c_str()); }
}

void Engine::stepPhysics() {
    for (auto& o : objects)
        if (auto body = o->get<BodyComponent>()) body->pushToPhysics();
    contactListener.events.clear();
    world->Step(dt, 8, 3);
    for (auto& e : contactListener.events) {
        e.a->contact(*e.b, e.begin);
        e.b->contact(*e.a, e.begin);
    }
    contactListener.events.clear();
    for (auto& o : objects) {
        auto body = o->get<BodyComponent>();
        if (!body) continue;
        body->pullFromPhysics();
        if (body->isDynamic() && body->y > height * 2) o->alive = false;
    }
}

void Engine::updateView() {
    GameObject* player = find("player");
    BodyComponent* body = player ? player->get<BodyComponent>() : nullptr;
    float halfW = width / 2.0f;
    float x = body ? body->centerX() : halfW;
    x = std::clamp(x, halfW, std::max(halfW, levelWidth - halfW));
    view.setCenter(x, height / 2.0f);
}

void Engine::render() {
    SDL_SetRenderDrawColor(renderer, background.r, background.g, background.b, 255);
    SDL_RenderClear(renderer);
    for (auto& o : objects) o->draw();
    SDL_RenderPresent(renderer);
}

void Engine::loadPrefabs(const std::string& path) {
    std::ifstream file(path);
    if (!file) { std::cerr << "[Engine] Could not open " << path << "\n"; return; }
    prefabs = json::parse(file);
}

std::unique_ptr<GameObject> Engine::create(const std::string& prefab, const json& overrides) {
    auto obj = std::make_unique<GameObject>();
    const json& def = prefabs.at(prefab);
    obj->tag = def.value("tag", "");
    for (json component : def.at("components")) {
        std::string type = component.at("type");
        if (overrides.contains(type)) component.merge_patch(overrides[type]);
        ComponentFactory::add(*obj, component);
    }
    obj->initialize();
    return obj;
}

void Engine::spawn(const std::string& prefab, const json& overrides) {
    pending.push_back(create(prefab, overrides));
}

GameObject* Engine::find(const std::string& tag) {
    for (auto& o : objects)
        if (o->alive && o->tag == tag) return o.get();
    return nullptr;
}

std::vector<b2Fixture*> Engine::queryAABB(const SDL_FRect& area) {
    struct Callback : b2QueryCallback {
        std::vector<b2Fixture*> hits;
        bool ReportFixture(b2Fixture* fixture) override {
            hits.push_back(fixture);
            return true;
        }
    } callback;
    b2AABB box;
    box.lowerBound = b2Vec2(area.x / PPM, area.y / PPM);
    box.upperBound = b2Vec2((area.x + area.w) / PPM, (area.y + area.h) / PPM);
    world->QueryAABB(&callback, box);
    return callback.hits;
}

b2Fixture* Engine::rayCast(SDL_FPoint from, SDL_FPoint to, const std::function<bool(b2Fixture*)>& accept,
                           SDL_FPoint& hitPoint) {
    struct Callback : b2RayCastCallback {
        const std::function<bool(b2Fixture*)>& accept;
        b2Fixture* hit = nullptr;
        b2Vec2 point;
        explicit Callback(const std::function<bool(b2Fixture*)>& a) : accept(a) {}
        float ReportFixture(b2Fixture* fixture, const b2Vec2& p, const b2Vec2&, float fraction) override {
            if (!accept(fixture)) return -1.0f;
            hit = fixture;
            point = p;
            return fraction;
        }
    } callback(accept);
    b2Vec2 a(from.x / PPM, from.y / PPM), b(to.x / PPM, to.y / PPM);
    if (b2DistanceSquared(a, b) < 1e-6f) return nullptr;
    world->RayCast(&callback, a, b);
    hitPoint = callback.hit ? SDL_FPoint{callback.point.x * PPM, callback.point.y * PPM} : to;
    return callback.hit;
}

void Engine::requestLevel(const std::string& path) { requestedLevel = path; }

void Engine::loadLevel(const std::string& path) {
    std::ifstream file(path);
    if (!file) { std::cerr << "[Engine] Could not open " << path << "\n"; running = false; return; }
    json level = json::parse(file);

    objects.clear();
    pending.clear();
    collected = 0;
    won = false;
    currentLevel = path;
    levelName = level.value("name", path);
    nextLevel = level.value("next", "");
    required = level.value("required", 0);
    levelWidth = level.value("width", float(width));
    Sounds::playMusic(level.value("music", ""));
    if (level.contains("background")) {
        auto bg = level["background"];
        background = {Uint8(bg[0]), Uint8(bg[1]), Uint8(bg[2]), 255};
    }

    for (const json& entry : level.at("objects"))
        objects.push_back(create(entry.at("prefab"), entry.value("set", json::object())));

    std::ofstream(SAVE_FILE) << json{{"level", path}}.dump(2);
    std::cout << "[Engine] Loaded " << objects.size() << " objects from " << path << "\n";
}

void Engine::finishLevel() {
    Sounds::play("level_complete");
    if (!nextLevel.empty()) { requestLevel(nextLevel); return; }
    won = true;
    Sounds::playMusic("win");
    for (auto& o : objects)
        if (o->tag == "enemy" || o->tag == "projectile") o->alive = false;
    std::remove(SAVE_FILE);
}

std::string Engine::loadProgress() {
    std::ifstream file(SAVE_FILE);
    if (file) {
        try { return json::parse(file).value("level", "assets/level1.json"); } catch (...) {}
    }
    return "assets/level1.json";
}
