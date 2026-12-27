#include "audio.h"

#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>

#include <algorithm>
#include <filesystem>
#include <format>
#include <random>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "../utils/logger.h"

namespace {

bool initialized = false;
bool mixerReady = false;

int masterVolume = 100;
int characterVolume = 100;
int gameVolume = 100;
int musicVolume = 100;
int musicOutputPercent = 100;

Mix_Music* backgroundMusic = nullptr;
std::unordered_map<std::string, Mix_Chunk*> chunks;
std::unordered_set<std::string> missingAssets;
std::string desiredMusicAsset = "sounds/sound_nen_1.wav";
std::string loadedMusicAsset;

constexpr int BOARD_MUSIC_OUTPUT_PERCENT = 20;

std::string assetPath(const std::string& relativePath) {
    std::vector<std::filesystem::path> bases;
    bases.emplace_back("assets");

    if (char* basePath = SDL_GetBasePath()) {
        std::filesystem::path base(basePath);
        bases.push_back(base / "assets");
        bases.push_back(base / ".." / "assets");
        bases.push_back(base / ".." / ".." / "assets");
        SDL_free(basePath);
    }

    for (const auto& base : bases) {
        std::filesystem::path candidate = base / relativePath;
        if (std::filesystem::exists(candidate)) {
            return candidate.string();
        }
    }

    return (std::filesystem::path("assets") / relativePath).string();
}

std::string resolveAudioPath(const std::string& relativePath) {
    std::string path = assetPath(relativePath);
    if (std::filesystem::exists(path)) return path;

    std::filesystem::path alternative(relativePath);
    if (alternative.extension() == ".wav") {
        alternative.replace_extension(".mp3");
        std::string mp3Path = assetPath(alternative.string());
        if (std::filesystem::exists(mp3Path)) return mp3Path;
    }

    return path;
}

int clampVolume(int value) {
    return std::clamp(value, 0, 100);
}

int mixVolume(int categoryVolume) {
    return MIX_MAX_VOLUME * clampVolume(masterVolume) * clampVolume(categoryVolume) / 10000;
}

int mixMusicVolume() {
    return MIX_MAX_VOLUME *
           clampVolume(masterVolume) *
           clampVolume(musicVolume) *
           clampVolume(musicOutputPercent) / 1000000;
}

void logMissingOnce(const std::string& path) {
    if (missingAssets.insert(path).second) {
        Logger::log("SDL audio asset not found: " + path, Logger::Level::DEBUG);
    }
}

Mix_Chunk* loadChunk(const std::string& relativePath) {
    if (!mixerReady) return nullptr;

    auto found = chunks.find(relativePath);
    if (found != chunks.end()) return found->second;

    std::string path = resolveAudioPath(relativePath);
    if (!std::filesystem::exists(path)) {
        logMissingOnce(path);
        return nullptr;
    }

    Mix_Chunk* chunk = Mix_LoadWAV(path.c_str());
    if (!chunk) {
        Logger::log(std::string("SDL audio load failed: ") + path + " - " + Mix_GetError(),
                    Logger::Level::WARNING);
        return nullptr;
    }

    chunks[relativePath] = chunk;
    return chunk;
}

void playChunk(const std::string& relativePath, int categoryVolume) {
    Mix_Chunk* chunk = loadChunk(relativePath);
    if (!chunk) return;

    Mix_VolumeChunk(chunk, mixVolume(categoryVolume));
    Mix_PlayChannel(-1, chunk, 0);
}

}

namespace SDLAudio {

void init() {
    if (initialized) return;
    initialized = true;

    if ((SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO) == 0) {
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
            Logger::log(std::string("SDL audio init failed: ") + SDL_GetError(),
                        Logger::Level::WARNING);
            return;
        }
    }

    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) != 0) {
        Logger::log(std::string("SDL mixer init failed: ") + Mix_GetError(),
                    Logger::Level::WARNING);
        return;
    }

    Mix_AllocateChannels(16);
    mixerReady = true;
}

void close() {
    if (!initialized) return;

    if (backgroundMusic) {
        Mix_HaltMusic();
        Mix_FreeMusic(backgroundMusic);
        backgroundMusic = nullptr;
    }

    for (auto& [path, chunk] : chunks) {
        (void)path;
        if (chunk) Mix_FreeChunk(chunk);
    }
    chunks.clear();

    if (mixerReady) {
        Mix_CloseAudio();
        mixerReady = false;
    }

    initialized = false;
}

void setVolumes(int newMasterVolume,
                int newCharacterVolume,
                int newGameVolume,
                int newMusicVolume) {
    masterVolume = clampVolume(newMasterVolume);
    characterVolume = clampVolume(newCharacterVolume);
    gameVolume = clampVolume(newGameVolume);
    musicVolume = clampVolume(newMusicVolume);

    if (mixerReady) {
        Mix_VolumeMusic(mixMusicVolume());
    }
}

void playClick() {
    playChunk("sounds/sound_click.wav", gameVolume);
}

void playStart() {
    playChunk("sounds/sound_start.wav", gameVolume);
}

void playWinDao() {
    playChunk("sounds/sound_win_dao.wav", gameVolume);
}

void playWinPhat() {
    playChunk("sounds/sound_win_phat.wav", gameVolume);
}

void playDraw() {
    playChunk("sounds/sound_draw.wav", gameVolume);
}

void playCharacterMove(int player) {
    static std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> dist(1, 4);
    int index = dist(rng);
    std::string prefix = (player == 0) ? "sound_nv_dao_" : "sound_nv_phat_";
    playChunk(std::format("sounds/{}{}.wav", prefix, index), characterVolume);
}

void playMenuMusic() {
    musicOutputPercent = 100;
    desiredMusicAsset = "sounds/sound_nen_1.wav";
    playMusic();
}

void playBoardMusic() {
    musicOutputPercent = BOARD_MUSIC_OUTPUT_PERCENT;
    desiredMusicAsset = "sounds/sound_nen_2.wav";
    playMusic();
}

void playMusic() {
    if (!mixerReady) return;

    if (loadedMusicAsset != desiredMusicAsset && backgroundMusic) {
        Mix_HaltMusic();
        Mix_FreeMusic(backgroundMusic);
        backgroundMusic = nullptr;
        loadedMusicAsset.clear();
    }

    if (!backgroundMusic) {
        std::string path = resolveAudioPath(desiredMusicAsset);
        if (!std::filesystem::exists(path)) {
            logMissingOnce(path);
            return;
        }

        backgroundMusic = Mix_LoadMUS(path.c_str());
        if (!backgroundMusic) {
            Logger::log(std::string("SDL music load failed: ") + path + " - " + Mix_GetError(),
                        Logger::Level::WARNING);
            return;
        }

        loadedMusicAsset = desiredMusicAsset;
    }

    Mix_VolumeMusic(mixMusicVolume());
    if (Mix_PlayingMusic() == 0) {
        Mix_PlayMusic(backgroundMusic, -1);
    }
}

void prepareResultAudio() {
    if (!mixerReady) return;

    Mix_HaltMusic();
    Mix_HaltChannel(-1);
}

}
