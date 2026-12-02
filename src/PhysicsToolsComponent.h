#pragma once
#include <cmath>
#include <vector>
#include "BodyComponent.h"
#include "Input.h"

class PhysicsToolsComponent : public Component {
public:
    PhysicsToolsComponent(GameObject& parent, float range, float pushForce, float launchSpeed, float spinSpeed)
        : Component(parent), range(range), pushForce(pushForce), launchSpeed(launchSpeed), spinSpeed(spinSpeed) {}

    void update() override {
        SDL_FPoint mouse = Engine::view.toWorld(float(Input::mouseX()), float(Input::mouseY()));

        if (Input::wasMouseClicked(SDL_BUTTON_LEFT))
            Engine::spawn("Crate", {{"Body", {{"x", mouse.x - 16}, {"y", mouse.y - 16}}}});

        if (Input::wasMouseClicked(SDL_BUTTON_RIGHT)) removeAt(mouse);

        bool push = Input::isKeyDown(SDLK_f);
        bool launch = Input::wasKeyPressed(SDLK_e);
        bool spin = Input::wasKeyPressed(SDLK_r);
        if (!push && !launch && !spin) return;

        auto me = parent().get<BodyComponent>();
        for (BodyComponent* crate : cratesNear(me->centerX(), me->centerY())) {
            if (push) {
                float dx = crate->centerX() - me->centerX(), dy = crate->centerY() - me->centerY();
                float len = std::max(1.0f, std::hypot(dx, dy));
                crate->applyForce(dx / len * pushForce * crate->mass(), dy / len * pushForce * crate->mass());
            }
            if (launch) crate->setLinearVelocity(crate->vx, -launchSpeed);
            if (spin) {
                crate->setLinearVelocity(crate->vx, std::min(crate->vy, -launchSpeed / 2));
                crate->setAngularVelocity(spinSpeed);
            }
        }
    }

    void draw() override {}

private:
    float range, pushForce, launchSpeed, spinSpeed;

    std::vector<BodyComponent*> cratesNear(float cx, float cy) {
        std::vector<BodyComponent*> result;
        for (b2Fixture* f : Engine::queryAABB({cx - range, cy - range, range * 2, range * 2})) {
            GameObject* o = BodyComponent::objectOf(f->GetBody());
            if (!o || !o->alive || o->tag != "crate") continue;
            auto body = o->get<BodyComponent>();
            if (std::hypot(body->centerX() - cx, body->centerY() - cy) <= range) result.push_back(body);
        }
        return result;
    }

    void removeAt(SDL_FPoint p) {
        b2Vec2 point = BodyComponent::toMeters(p.x, p.y);
        for (b2Fixture* f : Engine::queryAABB({p.x - 1, p.y - 1, 2, 2})) {
            GameObject* o = BodyComponent::objectOf(f->GetBody());
            if (!o || !o->alive || !f->TestPoint(point)) continue;
            if (o->tag == "crate" || o->tag == "enemy" || o->tag == "projectile") {
                o->alive = false;
                return;
            }
        }
    }
};
