#pragma once
#include <string>
#include "HealthComponent.h"

class CheckpointComponent : public Component {
public:
    CheckpointComponent(GameObject& parent, const std::string& activeTexture)
        : Component(parent), activeTexture(activeTexture) {}

    void onContact(GameObject& other, bool begin) override {
        if (!begin || active || other.tag != "player") return;
        active = true;
        Sounds::play("checkpoint");
        auto body = parent().get<BodyComponent>();
        auto pBody = other.get<BodyComponent>();
        auto health = other.get<HealthComponent>();
        health->spawnX = body->centerX() - pBody->w / 2;
        health->spawnY = body->y + body->h - pBody->h;
        parent().get<SpriteComponent>()->setTexture(activeTexture);
    }

    void update() override {}
    void draw() override {}

private:
    std::string activeTexture;
    bool active = false;
};
