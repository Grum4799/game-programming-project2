#pragma once
#include "HealthComponent.h"

class HazardComponent : public Component {
public:
    HazardComponent(GameObject& parent, bool destroyOnHit) : Component(parent), destroyOnHit(destroyOnHit) {}

    void onContact(GameObject& other, bool begin) override {
        if (other.tag == "player") touchingPlayer = begin;
    }

    void update() override {
        if (!touchingPlayer || !parent().alive) return;
        GameObject* player = Engine::find("player");
        if (!player) return;
        player->get<HealthComponent>()->hurt();
        if (destroyOnHit) parent().alive = false;
    }

    void draw() override {}

private:
    bool destroyOnHit;
    bool touchingPlayer = false;
};
