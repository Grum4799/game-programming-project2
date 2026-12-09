#pragma once
#include <cmath>
#include "SpriteComponent.h"

class ImpactFlashComponent : public Component {
public:
    ImpactFlashComponent(GameObject& parent, float duration) : Component(parent), duration(duration) {}

    void onContact(GameObject& other, bool begin) override {
        if (!begin) return;
        auto otherBody = other.get<BodyComponent>();
        if (!otherBody || otherBody->body->GetFixtureList()->IsSensor()) return;
        timer = duration;
        auto me = parent().get<BodyComponent>();
        if (std::hypot(me->vx - otherBody->vx, me->vy - otherBody->vy) > 200) Sounds::play("crate_hit");
    }

    void update() override {
        timer = std::max(0.0f, timer - Engine::dt);
        float t = duration > 0 ? timer / duration : 0;
        auto sprite = parent().get<SpriteComponent>();
        sprite->tint = {255, Uint8(255 - 115 * t), Uint8(255 - 215 * t), 255};
    }

    void draw() override {}

private:
    float duration, timer = 0;
};
