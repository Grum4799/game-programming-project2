#pragma once
#include <SDL2/SDL.h>
#include <set>


class Input {
public:
    static void beginFrame() {
        keysPressed.clear();
        buttonsClicked.clear();
    }

    static void processEvent(const SDL_Event& event) {
        switch (event.type) {
            case SDL_KEYDOWN:
                if (!event.key.repeat) keysPressed.insert(event.key.keysym.sym);
                keysDown.insert(event.key.keysym.sym);
                break;
            case SDL_KEYUP:
                keysDown.erase(event.key.keysym.sym);
                break;
            case SDL_MOUSEBUTTONDOWN:
                buttonsDown.insert(event.button.button);
                buttonsClicked.insert(event.button.button);
                mx = event.button.x;
                my = event.button.y;
                break;
            case SDL_MOUSEBUTTONUP:
                buttonsDown.erase(event.button.button);
                break;
            case SDL_MOUSEMOTION:
                mx = event.motion.x;
                my = event.motion.y;
                break;
        }
    }

    static bool isKeyDown(SDL_Keycode key) { return keysDown.count(key) > 0; }
    static bool wasKeyPressed(SDL_Keycode key) { return keysPressed.count(key) > 0; }
    static bool isMouseDown(Uint8 button) { return buttonsDown.count(button) > 0; }
    static bool wasMouseClicked(Uint8 button) { return buttonsClicked.count(button) > 0; }
    static int mouseX() { return mx; }
    static int mouseY() { return my; }

private:
    static std::set<SDL_Keycode> keysDown;
    static inline std::set<SDL_Keycode> keysPressed;
    static inline std::set<Uint8> buttonsDown, buttonsClicked;
    static inline int mx = 0, my = 0;
};
