#pragma once
#include <cmath>
#include "BodyComponent.h"

class PickupComponent : public Component {
public:
    PickupComponent(GameObject& parent, int value) : Component(parent), value(value) {}

    void initialize() override { baseY = parent().get<BodyComponent>()->y; }

    void onContact(GameObject& other, bool begin) override {
        if (!begin || other.tag != "player" || !parent().alive) return;
        Engine::collected += value;
        Sounds::play("pickup");
        parent().alive = false;
    }

    void update() override {
        t += Engine::dt;
        parent().get<BodyComponent>()->y = baseY + std::sin(t * 4) * 4;
    }

    void draw() override {}

private:
    int value;
    float baseY = 0, t = 0;
};
