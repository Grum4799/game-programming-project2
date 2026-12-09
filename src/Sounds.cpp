#include "Sounds.h"
#include <fstream>
#include <iostream>
#include "Engine.h"

bool Sounds::enabled = false;
std::string Sounds::currentMusic;
std::unordered_map<std::string, Mix_Chunk*> Sounds::sounds;
std::unordered_map<std::string, Mix_Music*> Sounds::music;

bool Sounds::init() {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0) { SDL_Log("Audio init: %s", SDL_GetError()); return false; }
    Mix_Init(MIX_INIT_OGG | MIX_INIT_MP3);
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) { SDL_Log("Mix_OpenAudio: %s", Mix_GetError()); return false; }
    Mix_AllocateChannels(16);
    enabled = true;
    return true;
}

void Sounds::load(const std::string& manifestPath) {
    if (!enabled) return;
    std::ifstream file(manifestPath);
    if (!file) { std::cerr << "[Sounds] Could not open " << manifestPath << "\n"; return; }
    json manifest = json::parse(file);
    json soundList = manifest.value("sounds", json::object());
    json musicList = manifest.value("music", json::object());

    for (auto& [key, path] : soundList.items()) {
        std::string p = path.get<std::string>();
        Mix_Chunk* chunk = Mix_LoadWAV(p.c_str());
        if (!chunk) { std::cout << "[Sounds] Skipped " << p << "\n"; continue; }
        sounds[key] = chunk;
    }
    for (auto& [key, path] : musicList.items()) {
        std::string p = path.get<std::string>();
        Mix_Music* track = Mix_LoadMUS(p.c_str());
        if (!track) { std::cout << "[Sounds] Skipped " << p << "\n"; continue; }
        music[key] = track;
    }
    std::cout << "[Sounds] Loaded " << sounds.size() << " sounds and " << music.size() << " music tracks from " << manifestPath << "\n";
}

void Sounds::play(const std::string& key) {
    auto it = sounds.find(key);
    if (it != sounds.end()) Mix_PlayChannel(-1, it->second, 0);
}

void Sounds::playMusic(const std::string& key) {
    if (key == currentMusic) return;
    currentMusic = key;
    auto it = music.find(key);
    if (it == music.end()) { Mix_HaltMusic(); return; }
    Mix_PlayMusic(it->second, -1);
}

void Sounds::stopMusic() {
    currentMusic.clear();
    if (enabled) Mix_HaltMusic();
}

void Sounds::setSoundVolume(int volume) { if (enabled) Mix_Volume(-1, volume); }

void Sounds::setMusicVolume(int volume) { if (enabled) Mix_VolumeMusic(volume); }

void Sounds::clear() {
    if (!enabled) return;
    Mix_HaltChannel(-1);
    Mix_HaltMusic();
    for (auto& pair : sounds) Mix_FreeChunk(pair.second);
    for (auto& pair : music) Mix_FreeMusic(pair.second);
    sounds.clear();
    music.clear();
    Mix_CloseAudio();
    Mix_Quit();
    enabled = false;
}
