#pragma once
#include <SDL2/SDL_mixer.h>
#include <string>
#include <unordered_map>

class Sounds {
public:
    static bool init();
    static void load(const std::string& manifestPath);
    static void play(const std::string& key);
    static void playMusic(const std::string& key);
    static void stopMusic();
    static void setSoundVolume(int volume);
    static void setMusicVolume(int volume);
    static void clear();

private:
    static bool enabled;
    static std::string currentMusic;
    static std::unordered_map<std::string, Mix_Chunk*> sounds;
    static std::unordered_map<std::string, Mix_Music*> music;
};
