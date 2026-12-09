#pragma once
#include <string>
#include "SpriteComponent.h"


class GoalComponent : public Component {
public:
    GoalComponent(GameObject& parent, const std::string& unlockedTexture)
        : Component(parent), unlockedTexture(unlockedTexture) {}

    void onContact(GameObject& other, bool begin) override {
        if (other.tag == "player") touchingPlayer = begin;
    }

    void update() override {
        if (Engine::won || Engine::collected < Engine::required) return;
        if (!unlocked) {
            unlocked = true;
            Sounds::play("door_unlock");
            parent().get<SpriteComponent>()->setTexture(unlockedTexture);
        }
        if (touchingPlayer) Engine::finishLevel();
    }

    void draw() override {}

private:
    std::string unlockedTexture;
    bool unlocked = false;
    bool touchingPlayer = false;
};
