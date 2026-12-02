#pragma once
#include <algorithm>
#include <cstdint>
#include "Engine.h"

class BodyComponent : public Component {
public:
    float x, y, w, h, vx, vy, angle;
    bool gravity, solid, collides;

    GameObject* ground = nullptr;
    bool hitSolid = false;
    b2Body* body = nullptr;

    static constexpr float maxFallSpeed = 900.0f;

    BodyComponent(GameObject& parent, float x, float y, float w, float h, float vx, float vy,
                  float angle, bool gravity, bool solid, bool collides)
        : Component(parent), x(x), y(y), w(w), h(h), vx(vx), vy(vy), angle(angle),
          gravity(gravity), solid(solid), collides(collides) {
        b2BodyDef def;
        if (solid) def.type = b2_staticBody;
        else if (collides) def.type = b2_dynamicBody;
        else def.type = b2_kinematicBody;
        def.position = toMeters(x + w / 2, y + h / 2);
        def.angle = angle * b2_pi / 180.0f;
        def.linearVelocity = b2Vec2(vx / Engine::PPM, vy / Engine::PPM);
        def.fixedRotation = true;
        def.gravityScale = gravity ? 1.0f : 0.0f;
        def.bullet = collides && !gravity;
        def.userData.pointer = reinterpret_cast<uintptr_t>(&parent);
        body = Engine::world->CreateBody(&def);

        float hw = w / 2 / Engine::PPM, hh = h / 2 / Engine::PPM;
        b2PolygonShape shape;
        if (def.type == b2_dynamicBody && gravity) {
            float bevel = std::min(3.0f / Engine::PPM, hw / 2);
            b2Vec2 v[6] = {{-hw, -hh}, {hw, -hh}, {hw, hh - bevel}, {hw - bevel, hh}, {-hw + bevel, hh}, {-hw, hh - bevel}};
            shape.Set(v, 6);
        } else {
            shape.SetAsBox(hw, hh);
        }

        b2FixtureDef fixture;
        fixture.shape = &shape;
        fixture.density = 1.0f;
        fixture.friction = gravity ? 0.0f : 0.3f;
        fixture.isSensor = !solid && !(collides && gravity);
        body->CreateFixture(&fixture);
        syncCache();
    }

    ~BodyComponent() override {
        if (body && Engine::world) Engine::world->DestroyBody(body);
    }

    float centerX() const { return x + w / 2; }
    float centerY() const { return y + h / 2; }

    bool overlaps(const BodyComponent& o) const {
        return x < o.x + o.w && x + w > o.x && y < o.y + o.h && y + h > o.y;
    }

    void update() override {}
    void draw() override {}

    void pushToPhysics() {
        if (body->GetType() == b2_staticBody) {
            if (body->IsEnabled() != solid) body->SetEnabled(solid);
            return;
        }
        if (x != cacheX || y != cacheY || angle != cacheAngle)
            body->SetTransform(toMeters(x + w / 2, y + h / 2), angle * b2_pi / 180.0f);
        if (gravity) vy = std::min(vy, maxFallSpeed);
        body->SetLinearVelocity(b2Vec2(vx / Engine::PPM, vy / Engine::PPM));
    }

    void pullFromPhysics() {
        if (body->GetType() == b2_staticBody) return;
        b2Vec2 p = body->GetPosition();
        b2Vec2 v = body->GetLinearVelocity();
        x = p.x * Engine::PPM - w / 2;
        y = p.y * Engine::PPM - h / 2;
        vx = v.x * Engine::PPM;
        vy = v.y * Engine::PPM;
        angle = body->GetAngle() * 180.0f / b2_pi;
        syncCache();
        readContacts();
    }

    static GameObject* objectOf(b2Body* b) {
        return b ? reinterpret_cast<GameObject*>(b->GetUserData().pointer) : nullptr;
    }

    static b2Vec2 toMeters(float px, float py) { return b2Vec2(px / Engine::PPM, py / Engine::PPM); }

private:
    float cacheX = 0, cacheY = 0, cacheAngle = 0;

    void syncCache() { cacheX = x; cacheY = y; cacheAngle = angle; }

    void readContacts() {
        ground = nullptr;
        hitSolid = false;
        if (!collides) return;
        for (b2ContactEdge* edge = body->GetContactList(); edge; edge = edge->next) {
            b2Contact* c = edge->contact;
            if (!c->IsTouching() || !c->IsEnabled()) continue;
            b2Body* other = edge->other;
            if (other->GetType() != b2_staticBody) continue;
            hitSolid = true;
            if (c->GetFixtureA()->IsSensor() || c->GetFixtureB()->IsSensor()) continue;
            b2WorldManifold wm;
            c->GetWorldManifold(&wm);
            float down = c->GetFixtureA()->GetBody() == body ? wm.normal.y : -wm.normal.y;
            if (down > 0.5f) ground = objectOf(other);
        }
    }
};

inline BodyComponent* findBody(const std::string& tag) {
    GameObject* o = Engine::find(tag);
    return o ? o->get<BodyComponent>() : nullptr;
}
