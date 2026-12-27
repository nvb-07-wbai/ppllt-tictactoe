 

/**
 * SDL Interaction cpp implementation
 *
 */
#include "interaction.h"
#include "audio.h"


/* ---------- Importing ---------- */
#include <algorithm>
#include <chrono>
#include <format>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>

#include "../utils/logger.h"

/* ---------- Definitions ---------- */
namespace {
int safeStoi(const std::string& s, int fallback) {
    try {
        return std::stoi(s);
    } catch (...) {
        return fallback;
    }
}
}  // namespace

// Throws QuitException when an SDL_QUIT event is received.
bool SDLInteraction::waitForQuit(SDL_Event& e) {
    if (e.type == SDL_QUIT) throw QuitException();
    return false;
}

SDLInteraction::SDLInteraction()
    : screenW(800), screenH(800), padding(60), boardSize(3) {
}

SDLInteraction::~SDLInteraction() {
}


/**
 * Mô tả: Khởi tạo hệ thống interaction cho SDL.
 * Đầu vào:
 *   - config: cấu hình runtime của chương trình.
 * Đầu ra: Không có.
 * Tác dụng phụ:
 *   - Thiết lập trạng thái ban đầu cho input SDL.
 */
void SDLInteraction::init(const RunConfig& config) {
    
    
    
    screenW = config.screenWidth;
    screenH = config.screenHeight;
    padding = config.boardPadding;
}

int SDLInteraction::getCellSize() const {
    constexpr int STATUS_BAR_H = 40;
    int availW = screenW - 2 * padding;
    int availH = screenH - STATUS_BAR_H - 2 * padding;
    int area   = std::min(availW, availH);
    return area / boardSize;
}
 
int SDLInteraction::getBoardOriginX() const {
    return (screenW - getCellSize() * boardSize) / 2;
}
 
int SDLInteraction::getBoardOriginY() const {
    constexpr int STATUS_BAR_H = 40;
    return (screenH - STATUS_BAR_H - getCellSize() * boardSize) / 2;
}

SDL_Rect SDLInteraction::titleStartRect() const {
    int w = 380;
    int h = 72;
    return {(screenW - w) / 2, screenH / 2 + 38, w, h};
}

SDL_Rect SDLInteraction::titleSettingsRect() const {
    SDL_Rect start = titleStartRect();
    return {start.x, start.y + 94, start.w, start.h};
}

SDL_Rect SDLInteraction::settingsBackRect() const {
    return {screenW / 2 - 120, screenH - 150, 240, 58};
}

SDL_Rect SDLInteraction::settingsMinusRect(int row) const {
    return {screenW / 2 - 230, 224 + row * 68, 54, 48};
}

SDL_Rect SDLInteraction::settingsPlusRect(int row) const {
    return {screenW / 2 + 176, 224 + row * 68, 54, 48};
}

SDL_Rect SDLInteraction::gameModeOptionRect(int option) const {
    int w = 260;
    int h = 86;
    int gap = 28;
    int totalW = w * 3 + gap * 2;
    int x = (screenW - totalW) / 2 + option * (w + gap);
    return {x, 260, w, h};
}

SDL_Rect SDLInteraction::gameModeInputRect() const {
    return {screenW / 2 - 220, 430, 440, 64};
}

SDL_Rect SDLInteraction::gameModeOkRect() const {
    return {screenW / 2 + 245, 430, 170, 64};
}

SDL_Rect SDLInteraction::numberMinusRect() const {
    return {screenW / 2 - 278, 455, 58, 64};
}

SDL_Rect SDLInteraction::numberPlusRect() const {
    return {screenW / 2 + 220, 455, 58, 64};
}

SDL_Rect SDLInteraction::numberInputRect() const {
    return {screenW / 2 - 190, 445, 380, 76};
}

SDL_Rect SDLInteraction::numberOkRect() const {
    return {screenW / 2 - 90, 545, 180, 54};
}

SDL_Rect SDLInteraction::ruleOptionRect(int option) const {
    int w = 420;
    int h = 62;
    int gap = 16;
    return {screenW / 2 - w / 2, 250 + option * (h + gap), w, h};
}

SDL_Rect SDLInteraction::ruleOkRect() const {
    return {screenW / 2 - 90, 505, 180, 54};
}

SDL_Rect SDLInteraction::levelOptionRect(int option) const {
    int w = 540;
    int h = 62;
    int gap = 16;
    return {screenW / 2 - w / 2, 250 + option * (h + gap), w, h};
}

SDL_Rect SDLInteraction::levelOkRect() const {
    return {screenW / 2 - 90, 505, 180, 54};
}

bool SDLInteraction::isInside(const SDL_Rect& rect, int x, int y) const {
    return x >= rect.x && x < rect.x + rect.w &&
           y >= rect.y && y < rect.y + rect.h;
}

bool SDLInteraction::selectBoundedNumber(int* value,
                                         int minValue,
                                         int maxValue,
                                         std::function<void(int)> onInputChanged) {
    if (!value) return false;

    auto clampValue = [&](int candidate) {
        if (candidate < minValue) return minValue;
        if (candidate > maxValue) return maxValue;
        return candidate;
    };

    int current = clampValue(*value);
    std::string input;
    if (onInputChanged) onInputChanged(current);

    auto commitInput = [&]() {
        int parsed = input.empty() ? current : safeStoi(input, current);
        if (parsed < minValue || parsed > maxValue) return false;
        *value = parsed;
        return true;
    };

    SDL_StartTextInput();
    SDL_Event e;
    while (SDL_WaitEvent(&e)) {
        waitForQuit(e);

        if (e.type == SDL_KEYDOWN) {
            SDL_Keycode key = e.key.keysym.sym;
            if (key == SDLK_ESCAPE) {
                SDL_StopTextInput();
                throw QuitException();
            }
            if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
                SDL_StopTextInput();
                return commitInput();
            }
            if (key == SDLK_BACKSPACE && !input.empty()) {
                input.pop_back();
                int preview = input.empty() ? current : clampValue(safeStoi(input, current));
                if (onInputChanged) onInputChanged(preview);
            }
        } else if (e.type == SDL_TEXTINPUT) {
            char ch = e.text.text[0];
            if (ch >= '0' && ch <= '9') {
                std::string next = input;
                if (next.empty()) {
                    next = std::string(1, ch);
                } else {
                    next += ch;
                    if (next.size() > 2) next.erase(next.begin());

                    // Fast overwrite behavior: if user types "4,5" we treat it as "5"
                    // instead of clamping "45" to maxValue.
                    int candidate = safeStoi(next, maxValue + 1);
                    if (candidate > maxValue) {
                        next = std::string(1, ch);
                    }
                }

                input = next;
                int preview = clampValue(safeStoi(input, current));
                if (onInputChanged) onInputChanged(preview);
            }
        } else if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) {
            int mx = e.button.x;
            int my = e.button.y;
            SDLAudio::playClick();
            if (isInside(numberMinusRect(), mx, my)) {
                current = clampValue(current - 1);
                input = std::to_string(current);
                if (onInputChanged) onInputChanged(current);
            } else if (isInside(numberPlusRect(), mx, my)) {
                current = clampValue(current + 1);
                input = std::to_string(current);
                if (onInputChanged) onInputChanged(current);
            } else if (isInside(numberInputRect(), mx, my)) {
                input.clear();
                if (onInputChanged) onInputChanged(current);
            } else if (isInside(numberOkRect(), mx, my)) {
                SDL_StopTextInput();
                return commitInput();
            }
        }
    }

    SDL_StopTextInput();
    return false;
}

/**
 * Mô tả: Tạm dừng chương trình trong SDL.
 *        - Nếu có timeout > 0: delay trong khoảng thời gian tương ứng.
 *        - Nếu timeout == 0: chờ người dùng tương tác (nhấn phím hoặc click chuột).
 * Đầu vào:
 *   - timeout: thời gian chờ (milliseconds). Nếu = 0 thì chờ event từ người dùng.
 * Đầu ra: Không có.
 * Tác dụng phụ:
 *   - Có thể block thread hiện tại.
 *   - Có thể ném QuitException nếu người dùng đóng cửa sổ.
 */
void SDLInteraction::pause(int timeout) {
// Nếu có timeout cụ thể -> delay trực tiếp bằng SDL
    if (timeout > 0) {
        Uint32 endTicks = SDL_GetTicks() + static_cast<Uint32>(timeout);
        SDL_Event e;
        while (SDL_GetTicks() < endTicks) {
            while (SDL_PollEvent(&e)) {
                waitForQuit(e);
            }
            SDL_Delay(10);
        }
        return;
    }
 
    SDL_Event e;
    while (SDL_WaitEvent(&e)) {
        waitForQuit(e);
        if (e.type == SDL_KEYDOWN || e.type == SDL_MOUSEBUTTONDOWN) return;
    }
}

bool SDLInteraction::selectTitleAction(TitleAction* action) {
    if (!action) return false;

    SDL_Event e;
    while (SDL_WaitEvent(&e)) {
        waitForQuit(e);

        if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) {
            throw QuitException();
        }

        if (e.type != SDL_MOUSEBUTTONDOWN || e.button.button != SDL_BUTTON_LEFT) {
            continue;
        }

        int mx = e.button.x;
        int my = e.button.y;
        SDLAudio::playClick();
        if (isInside(titleStartRect(), mx, my)) {
            *action = TitleAction::START_GAME;
            return true;
        }

        if (isInside(titleSettingsRect(), mx, my)) {
            *action = TitleAction::SETTINGS;
            return true;
        }
    }

    return false;
}

bool SDLInteraction::selectSettings(int* masterVolume,
                                    int* characterVolume,
                                    int* gameVolume,
                                    int* musicVolume) {
    if (!masterVolume || !characterVolume || !gameVolume || !musicVolume) {
        return false;
    }

    auto clampVolume = [](int value) {
        if (value < 0) return 0;
        if (value > 100) return 100;
        return value;
    };

    SDL_Event e;
    while (SDL_WaitEvent(&e)) {
        waitForQuit(e);

        if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) {
            return true;
        }

        if (e.type != SDL_MOUSEBUTTONDOWN || e.button.button != SDL_BUTTON_LEFT) {
            continue;
        }

        int mx = e.button.x;
        int my = e.button.y;
        SDLAudio::playClick();

        if (isInside(settingsBackRect(), mx, my)) {
            Logger::log("SDL settings closed.", Logger::Level::DEBUG);
            return true;
        }

        int* volumes[4] = {masterVolume, characterVolume, gameVolume, musicVolume};
        const char* labels[4] = {"master", "character", "game", "music"};
        for (int row = 0; row < 4; ++row) {
            if (isInside(settingsMinusRect(row), mx, my)) {
                *volumes[row] = clampVolume(*volumes[row] - 10);
                SDLAudio::setVolumes(*masterVolume, *characterVolume, *gameVolume, *musicVolume);
                Logger::log(std::format("SDL settings {} volume = {}",
                                        labels[row], *volumes[row]),
                            Logger::Level::DEBUG);
                return false;
            } else if (isInside(settingsPlusRect(row), mx, my)) {
                *volumes[row] = clampVolume(*volumes[row] + 10);
                SDLAudio::setVolumes(*masterVolume, *characterVolume, *gameVolume, *musicVolume);
                Logger::log(std::format("SDL settings {} volume = {}",
                                        labels[row], *volumes[row]),
                            Logger::Level::DEBUG);
                return false;
            }
        }
    }

    return false;
}


/**
 * Mô tả: Lấy input kích thước bàn cờ từ người dùng qua SDL.
 * Đầu vào:
 *   - size: con trỏ lưu kết quả kích thước.
 * Đầu ra:
 *   - true nếu input hợp lệ, false nếu không hợp lệ.
 * Tác dụng phụ:
 *   - Cập nhật giá trị tại size nếu thành công.
 */
bool SDLInteraction::selectSize(int* size,
                                std::function<void(int)> onInputChanged) {
    if (!size) return false;

    int current = (*size >= BOARD_N_MIN && *size <= BOARD_N_MAX) ? *size : BOARD_N_MIN;
    if (!selectBoundedNumber(&current, BOARD_N_MIN, BOARD_N_MAX, onInputChanged)) {
        Logger::log("selectSize: invalid input",
                    Logger::Level::WARNING);
        return false;
    }
 
    *size = current;
    boardSize = current;
    Logger::log("selectSize ok: " + std::to_string(current), Logger::Level::DEBUG);
    return true;
}


/**
 * Mô tả: Lấy input goal (số ô liên tiếp để thắng).
 * Đầu vào:
 *   - goal: con trỏ lưu giá trị goal.
 *   - size: kích thước bàn cờ hiện tại.
 * Đầu ra:
 *   - true nếu hợp lệ, false nếu không hợp lệ.
 * Tác dụng phụ:
 *   - Cập nhật goal nếu hợp lệ.
 */
bool SDLInteraction::selectGoal(int* goal, const int size,
                                std::function<void(int)> onInputChanged) {
    if (!goal) return false;

    int current = (*goal >= 3 && *goal <= size) ? *goal : 3;
    if (!selectBoundedNumber(&current, 3, size, onInputChanged)) {
        Logger::log("selectGoal: invalid input",
                    Logger::Level::WARNING);
        return false;
    }
 
    *goal = current;
    Logger::log("selectGoal ok: " + std::to_string(current), Logger::Level::DEBUG);
    return true;
}

bool SDLInteraction::selectEndRule(EndRule* rule,
                                   std::function<void(int)> onInputChanged) {
    if (!rule) return false;

    auto applyValue = [&](int val) {
        if (val < 1 || val > 3) {
            Logger::log("selectEndRule: invalid: " + std::to_string(val),
                        Logger::Level::WARNING);
            return false;
        }

        *rule = static_cast<EndRule>(val - 1);
        Logger::log("selectEndRule ok: " + std::to_string(val), Logger::Level::DEBUG);
        return true;
    };

    int selected = static_cast<int>(*rule) + 1;
    if (selected < 1 || selected > 3) selected = 0;
    if (onInputChanged) onInputChanged(selected);
    SDL_StartTextInput();
    SDL_Event e;
    while (SDL_WaitEvent(&e)) {
        waitForQuit(e);

        if (e.type == SDL_KEYDOWN) {
            SDL_Keycode key = e.key.keysym.sym;
            if (key == SDLK_ESCAPE) {
                SDL_StopTextInput();
                throw QuitException();
            }
            if (key >= SDLK_0 && key <= SDLK_9) {
                selected = static_cast<int>(key - SDLK_0);
                if (onInputChanged) {
                    if (selected >= 1 && selected <= 3) {
                        onInputChanged(selected);
                    } else {
                        onInputChanged(100 + selected);
                    }
                }
            }
            if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
                SDL_StopTextInput();
                return applyValue(selected);
            }
        } else if (e.type == SDL_TEXTINPUT) {
            char ch = e.text.text[0];
            if (ch >= '0' && ch <= '9') {
                selected = ch - '0';
                if (onInputChanged) {
                    if (selected >= 1 && selected <= 3) {
                        onInputChanged(selected);
                    } else {
                        onInputChanged(100 + selected);
                    }
                }
            }
        } else if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) {
            int mx = e.button.x;
            int my = e.button.y;
            SDLAudio::playClick();
            for (int i = 0; i < 3; ++i) {
                if (isInside(ruleOptionRect(i), mx, my)) {
                    selected = i + 1;
                    if (onInputChanged) onInputChanged(selected);
                    SDL_StopTextInput();
                    return applyValue(i + 1);
                }
            }
            if (isInside(ruleOkRect(), mx, my)) {
                SDL_StopTextInput();
                return applyValue(selected);
            }
        }
    }

    SDL_StopTextInput();
    return false;
}


/**
 * Mô tả: Lấy input chế độ chơi (PVP, PVE, EVE).
 * Đầu vào:
 *   - mode: con trỏ lưu giá trị GameMode.
 * Đầu ra:
 *   - true nếu hợp lệ, false nếu không hợp lệ.
 * Tác dụng phụ:
 *   - Cập nhật mode nếu hợp lệ.
 */
bool SDLInteraction::selectGameMode(GameMode* mode,
                                    std::function<void(int)> onInputChanged) {
    if (!mode) return false;

    auto applyValue = [&](int val) {
        if (val < 1 || val > 3) {
            Logger::log("selectGameMode: invalid: " + std::to_string(val),
                        Logger::Level::WARNING);
            return false;
        }

        *mode = static_cast<GameMode>(val - 1);
        Logger::log("selectGameMode ok: " + std::to_string(val), Logger::Level::DEBUG);
        return true;
    };

    int selected = static_cast<int>(*mode) + 1;
    if (selected < 1 || selected > 3) selected = 1;
    std::string input = std::to_string(selected);
    if (onInputChanged) onInputChanged(selected);

    SDL_StartTextInput();
    SDL_Event e;
    while (SDL_WaitEvent(&e)) {
        waitForQuit(e);

        if (e.type == SDL_KEYDOWN) {
            SDL_Keycode key = e.key.keysym.sym;
            if (key == SDLK_ESCAPE) {
                SDL_StopTextInput();
                throw QuitException();
            }
            if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
                SDL_StopTextInput();
                int val = input.empty() ? selected : safeStoi(input, selected);
                if ((val < 1 || val > 3) && onInputChanged) {
                    onInputChanged(100 + val);
                }
                return applyValue(val);
            }
            if (key == SDLK_BACKSPACE && !input.empty()) {
                input.pop_back();
                if (input.empty()) {
                    if (onInputChanged) onInputChanged(selected);
                } else if (onInputChanged) {
                    onInputChanged(safeStoi(input, selected));
                }
            }
        } else if (e.type == SDL_TEXTINPUT) {
            char ch = e.text.text[0];
            if (ch >= '0' && ch <= '9') {
                input = std::string(1, ch);
                if (onInputChanged) onInputChanged(ch - '0');
            }
        } else if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) {
            int mx = e.button.x;
            int my = e.button.y;
            SDLAudio::playClick();
            if (isInside(gameModeOkRect(), mx, my)) {
                SDL_StopTextInput();
                int val = input.empty() ? selected : safeStoi(input, selected);
                if ((val < 1 || val > 3) && onInputChanged) {
                    onInputChanged(100 + val);
                }
                return applyValue(val);
            }
            for (int i = 0; i < 3; ++i) {
                if (isInside(gameModeOptionRect(i), mx, my)) {
                    input = std::to_string(i + 1);
                    if (onInputChanged) onInputChanged(i + 1);
                    SDL_StopTextInput();
                    return applyValue(i + 1);
                }
            }
        }
    }

    SDL_StopTextInput();
    return false;
}


/**
 * Mô tả: Lấy input cấp độ bot.
 * Đầu vào:
 *   - levels: mảng lưu cấp độ bot.
 *   - index: vị trí bot cần gán.
 * Đầu ra:
 *   - true nếu hợp lệ, false nếu không hợp lệ.
 * Tác dụng phụ:
 *   - Cập nhật levels[index] nếu hợp lệ.
 */
bool SDLInteraction::selectBotLevel(BotLevel* levels, const int index,
                                    std::function<void(int)> onInputChanged) {
    if (!levels) return false;
    if (index < 0 || index > 1) {
        Logger::log("selectBotLevel: bad index: " + std::to_string(index),
                    Logger::Level::WARNING);
        return false;
    }

    auto applyValue = [&](int val) {
        if (val < 1 || val > 3) {
            Logger::log("selectBotLevel: invalid: " + std::to_string(val),
                        Logger::Level::WARNING);
            return false;
        }

        levels[index] = static_cast<BotLevel>(val - 1);
        Logger::log("selectBotLevel[" + std::to_string(index) + "] ok: " +
                    std::to_string(val), Logger::Level::DEBUG);
        return true;
    };

    int selected = static_cast<int>(levels[index]) + 1;
    if (selected < 1 || selected > 3) selected = 1;
    if (onInputChanged) onInputChanged(selected);
    SDL_StartTextInput();
    SDL_Event e;
    while (SDL_WaitEvent(&e)) {
        waitForQuit(e);

        if (e.type == SDL_KEYDOWN) {
            SDL_Keycode key = e.key.keysym.sym;
            if (key == SDLK_ESCAPE) {
                SDL_StopTextInput();
                throw QuitException();
            }
            if (key >= SDLK_1 && key <= SDLK_3) {
                selected = static_cast<int>(key - SDLK_0);
                if (onInputChanged) onInputChanged(selected);
            }
            if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
                SDL_StopTextInput();
                return applyValue(selected);
            }
        } else if (e.type == SDL_TEXTINPUT) {
            char ch = e.text.text[0];
            if (ch >= '1' && ch <= '3') {
                selected = ch - '0';
                if (onInputChanged) onInputChanged(selected);
            }
        } else if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) {
            int mx = e.button.x;
            int my = e.button.y;
            SDLAudio::playClick();
            if (isInside(levelOkRect(), mx, my)) {
                SDL_StopTextInput();
                return applyValue(selected);
            }
            for (int i = 0; i < 3; ++i) {
                if (isInside(levelOptionRect(i), mx, my)) {
                    if (onInputChanged) onInputChanged(i + 1);
                    SDL_StopTextInput();
                    return applyValue(i + 1);
                }
            }
        }
    }

    SDL_StopTextInput();
    return false;
}


/**
 * Mô tả: Lấy nước đi từ người chơi (row, col) qua SDL.
 * Đầu vào:
 *   - row: con trỏ lưu hàng.
 *   - col: con trỏ lưu cột.
 * Đầu ra:
 *   - true nếu lấy được input hợp lệ, false nếu không.
 * Tác dụng phụ:
 *   - Cập nhật row, col nếu hợp lệ.
 */
bool SDLInteraction::getPlayerMove(int* row,
                                   int* col,
                                   std::function<void()> onIdle) {
    
    
    
    
    if (!row || !col) return false;
 
    int cell  = getCellSize();
    int origX = getBoardOriginX();
    int origY = getBoardOriginY();
    int total = cell * boardSize;
 
    SDL_Event e;
    while (true) {
        if (!SDL_WaitEventTimeout(&e, 16)) {
            if (onIdle) onIdle();
            continue;
        }

        waitForQuit(e);
 
        if (e.type == SDL_KEYDOWN &&
            e.key.keysym.sym == SDLK_ESCAPE) {
            throw QuitException();
        }
 
        if (e.type == SDL_MOUSEBUTTONDOWN &&
            e.button.button == SDL_BUTTON_LEFT) {
 
            int mx = e.button.x;
            int my = e.button.y;
            SDLAudio::playClick();
 
            
            if (mx < origX || mx >= origX + total ||
                my < origY || my >= origY + total) {
                *row = -1;
                *col = -1;
                return true;
            }
 
            *col = (mx - origX) / cell;
            *row = (my - origY) / cell;
 
            std::ostringstream oss;
            oss << "getPlayerMove: pixel(" << mx << "," << my << ")"
                << " -> cell(" << *row << "," << *col << ")";
            Logger::log(oss.str(), Logger::Level::DEBUG);
 
            return true;
        }
    }
 
    return false;
}


/**
 * Mô tả: Dọn dẹp tài nguyên liên quan đến SDL interaction.
 * Đầu vào: Không có.
 * Đầu ra: Không có.
 * Tác dụng phụ:
 *   - Giải phóng hoặc reset trạng thái input nếu cần.
 */
void SDLInteraction::close() {
    
    
    SDL_StopTextInput();
    Logger::log("SDLInteraction closed.", Logger::Level::DEBUG);
}
