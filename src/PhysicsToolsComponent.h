#pragma once
#include <cmath>
#include <vector>
#include "BodyComponent.h"
#include "Input.h"

class PhysicsToolsComponent : public Component {
public:
    PhysicsToolsComponent(GameObject& parent, float range, float pushForce, float launchSpeed, float spinSpeed,
                          bool laserOn, float laserLength)
        : Component(parent), range(range), pushForce(pushForce), launchSpeed(launchSpeed), spinSpeed(spinSpeed),
          laserOn(laserOn), laserLength(laserLength) {}

    void update() override {
        auto me = parent().get<BodyComponent>();
        SDL_FPoint mouse = Engine::view.toWorld(float(Input::mouseX()), float(Input::mouseY()));
        queryTimer = std::max(0.0f, queryTimer - Engine::dt);

        if (Input::wasKeyPressed(SDLK_q)) { laserOn = !laserOn; Sounds::play("laser"); }
        if (laserOn) updateLaser(me, mouse);

        if (Input::wasMouseClicked(SDL_BUTTON_LEFT)) {
            Engine::spawn("Crate", {{"Body", {{"x", mouse.x - 16}, {"y", mouse.y - 16}}}});
            Sounds::play("crate_spawn");
        }

        if (Input::wasMouseClicked(SDL_BUTTON_RIGHT)) removeAt(mouse);

        bool push = Input::isKeyDown(SDLK_f);
        bool launch = Input::wasKeyPressed(SDLK_e);
        bool spin = Input::wasKeyPressed(SDLK_r);
        if (!push && !launch && !spin) return;
        if (launch || spin) Sounds::play("launch");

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

    void draw() override {
        SDL_Renderer* r = Engine::renderer;
        if (queryTimer > 0) {
            SDL_SetRenderDrawColor(r, 255, 214, 64, 255);
            drawRect(queryBox);
            for (const SDL_FRect& f : queryFound) drawRect(f);
        }
        if (!laserOn) return;
        SDL_FPoint a = Engine::view.toScreen(laserFrom.x, laserFrom.y);
        SDL_FPoint b = Engine::view.toScreen(laserTo.x, laserTo.y);
        SDL_SetRenderDrawColor(r, 255, 60, 60, 255);
        SDL_RenderDrawLineF(r, a.x, a.y, b.x, b.y);
        SDL_RenderDrawLineF(r, a.x, a.y + 1, b.x, b.y + 1);
        if (!laserHit) return;
        SDL_FRect dot{b.x - 3, b.y - 3, 6, 6};
        SDL_RenderFillRectF(r, &dot);
        SDL_SetRenderDrawColor(r, 80, 230, 255, 255);
        drawRect(laserHitBox);
    }

private:
    float range, pushForce, launchSpeed, spinSpeed;
    bool laserOn;
    float laserLength;
    SDL_FPoint laserFrom{}, laserTo{};
    bool laserHit = false;
    SDL_FRect laserHitBox{};
    SDL_FRect queryBox{};
    std::vector<SDL_FRect> queryFound;
    float queryTimer = 0;

    static SDL_FRect boundsOf(b2Fixture* f) {
        const b2AABB& box = f->GetAABB(0);
        return {box.lowerBound.x * Engine::PPM, box.lowerBound.y * Engine::PPM,
                (box.upperBound.x - box.lowerBound.x) * Engine::PPM, (box.upperBound.y - box.lowerBound.y) * Engine::PPM};
    }

    static void drawRect(const SDL_FRect& world) {
        SDL_FPoint p = Engine::view.toScreen(world.x, world.y);
        SDL_FRect screen{p.x, p.y, world.w, world.h};
        SDL_RenderDrawRectF(Engine::renderer, &screen);
    }

    void showQuery(const SDL_FRect& box, const std::vector<b2Fixture*>& found) {
        queryBox = box;
        queryFound.clear();
        for (b2Fixture* f : found) queryFound.push_back(boundsOf(f));
        queryTimer = 0.3f;
    }

    void updateLaser(BodyComponent* me, SDL_FPoint mouse) {
        laserFrom = {me->centerX(), me->centerY()};
        float dx = mouse.x - laserFrom.x, dy = mouse.y - laserFrom.y;
        float len = std::max(1.0f, std::hypot(dx, dy));
        SDL_FPoint end{laserFrom.x + dx / len * laserLength, laserFrom.y + dy / len * laserLength};
        b2Body* self = me->body;
        b2Fixture* hit = Engine::rayCast(laserFrom, end, [self](b2Fixture* f) {
            if (f->GetBody() == self) return false;
            GameObject* o = BodyComponent::objectOf(f->GetBody());
            return !f->IsSensor() || (o && o->tag == "enemy");
        }, laserTo);
        laserHit = hit != nullptr;
        if (hit) laserHitBox = boundsOf(hit);
    }

    std::vector<BodyComponent*> cratesNear(float cx, float cy) {
        SDL_FRect box{cx - range, cy - range, range * 2, range * 2};
        std::vector<BodyComponent*> result;
        std::vector<b2Fixture*> shown;
        for (b2Fixture* f : Engine::queryAABB(box)) {
            GameObject* o = BodyComponent::objectOf(f->GetBody());
            if (!o || !o->alive || o->tag != "crate") continue;
            auto body = o->get<BodyComponent>();
            if (std::hypot(body->centerX() - cx, body->centerY() - cy) > range) continue;
            result.push_back(body);
            shown.push_back(f);
        }
        showQuery(box, shown);
        return result;
    }

    void removeAt(SDL_FPoint p) {
        SDL_FRect box{p.x - 1, p.y - 1, 2, 2};
        b2Vec2 point = BodyComponent::toMeters(p.x, p.y);
        for (b2Fixture* f : Engine::queryAABB(box)) {
            GameObject* o = BodyComponent::objectOf(f->GetBody());
            if (!o || !o->alive || !f->TestPoint(point)) continue;
            if (o->tag == "crate" || o->tag == "enemy" || o->tag == "projectile") {
                showQuery(boundsOf(f), {});
                o->alive = false;
                Sounds::play("crate_remove");
                return;
            }
        }
        showQuery({p.x - 8, p.y - 8, 16, 16}, {});
    }
};
