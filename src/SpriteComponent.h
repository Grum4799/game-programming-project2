#pragma once
#include <cmath>
#include <string>
#include "BodyComponent.h"
#include "Textures.h"

class SpriteComponent : public Component {
public:
    bool visible = true;
    Uint8 alpha = 255;
    int offsetX = 0;
    SDL_Color tint{255, 255, 255, 255};

    SpriteComponent(GameObject& parent, const std::string& textureKey, bool flip, bool tile)
        : Component(parent), texture(Textures::get(textureKey)), flip(flip), tile(tile) {}

    void setTexture(const std::string& key) { texture = Textures::get(key); }

    void update() override {}

    void draw() override {
        auto body = parent().get<BodyComponent>();
        if (!visible || !body || !texture) return;

        if (body->vx < -1) facingLeft = true;
        if (body->vx > 1)  facingLeft = false;

        SDL_SetTextureAlphaMod(texture, alpha);
        SDL_SetTextureColorMod(texture, tint.r, tint.g, tint.b);
        if (tile) {
            drawTiled(*body);
        } else {
            SDL_FPoint screen = Engine::view.toScreen(body->x + offsetX, body->y);
            SDL_Rect dst{int(std::lround(screen.x)), int(std::lround(screen.y)), int(body->w), int(body->h)};
            SDL_RendererFlip f = (flip && facingLeft) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(Engine::renderer, texture, nullptr, &dst, body->angle, nullptr, f);
        }
        SDL_SetTextureAlphaMod(texture, 255);
        SDL_SetTextureColorMod(texture, 255, 255, 255);
    }

private:
    SDL_Texture* texture;
    bool flip, tile;
    bool facingLeft = false;

    void drawTiled(const BodyComponent& body) {
        int texW = 0, texH = 0;
        SDL_QueryTexture(texture, nullptr, nullptr, &texW, &texH);
        float size = std::min(body.w, body.h);
        SDL_FPoint c = Engine::view.toScreen(body.centerX() + offsetX, body.centerY());
        if (body.angle == 0) { c.x = std::round(c.x - body.w / 2) + body.w / 2; c.y = std::round(c.y - body.h / 2) + body.h / 2; }
        float rad = body.angle * 3.14159265f / 180.0f, cs = std::cos(rad), sn = std::sin(rad);

        for (float ty = 0; ty < body.h; ty += size) {
            for (float tx = 0; tx < body.w; tx += size) {
                float pw = std::min(size, body.w - tx), ph = std::min(size, body.h - ty);
                SDL_Rect src{0, 0, std::max(1, int(texW * pw / size)), std::max(1, int(texH * ph / size))};
                float lx = tx + pw / 2 - body.w / 2, ly = ty + ph / 2 - body.h / 2;
                float sx = c.x + lx * cs - ly * sn, sy = c.y + lx * sn + ly * cs;
                SDL_FRect dst{sx - pw / 2, sy - ph / 2, pw, ph};
                SDL_RenderCopyExF(Engine::renderer, texture, &src, &dst, body.angle, nullptr, SDL_FLIP_NONE);
            }
        }
    }
};
