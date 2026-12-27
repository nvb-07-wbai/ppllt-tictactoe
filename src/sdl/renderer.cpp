 

/**
 * SDL Renderer cpp implementation
 *
 */
#include "renderer.h"
#include "audio.h"

#include <SDL2/SDL_image.h>



#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <filesystem>
/* ---------- Importing ---------- */
#include <format>
#include <iostream>
#include <string>
#include <vector>

#include "../game/setup.h"
#include "../utils/config.h"
#include "../utils/logger.h"


 
namespace {
 

constexpr SDL_Color COLOR_BG        = {18,  18,  24,  255};
constexpr SDL_Color COLOR_GRID      = {0,   0,   0,   245};
constexpr SDL_Color COLOR_X         = {80,  220, 100, 255};
constexpr SDL_Color COLOR_O         = {220, 80,  80,  255};
 
constexpr int STATUS_BAR_H = 40;
constexpr float SYMBOL_PADDING = 0.12f;
constexpr int STROKE = 4;
 
void drawThickLine(SDL_Renderer* r, int x1, int y1, int x2, int y2, int thickness, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    float dx = static_cast<float>(x2 - x1);
    float dy = static_cast<float>(y2 - y1);
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.0f) return;
    float nx = -dy / len;
    float ny =  dx / len;
 
    int half = thickness / 2;
    for (int i = -half; i <= half; ++i) {
        int ox = static_cast<int>(nx * i);
        int oy = static_cast<int>(ny * i);
        SDL_RenderDrawLine(r, x1 + ox, y1 + oy, x2 + ox, y2 + oy);
    }
}
 
void drawCircle(SDL_Renderer* r, int cx, int cy, int radius, int thickness, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    int half = thickness / 2;
    for (int dr = -half; dr <= half; ++dr) {
        int rad = radius + dr;
        if (rad <= 0) continue;
        int x = rad, y = 0;
        int err = 0;
        while (x >= y) {
            SDL_RenderDrawPoint(r, cx + x, cy + y);
            SDL_RenderDrawPoint(r, cx + y, cy + x);
            SDL_RenderDrawPoint(r, cx - y, cy + x);
            SDL_RenderDrawPoint(r, cx - x, cy + y);
            SDL_RenderDrawPoint(r, cx - x, cy - y);
            SDL_RenderDrawPoint(r, cx - y, cy - x);
            SDL_RenderDrawPoint(r, cx + y, cy - x);
            SDL_RenderDrawPoint(r, cx + x, cy - y);
            ++y;
            err += 1 + 2 * y;
            if (2 * (err - x) + 1 > 0) { --x; err += 1 - 2 * x; }
        }
    }
}
 
void drawRect(SDL_Renderer* r, int x, int y, int w, int h, SDL_Color c, bool filled) {
    SDL_Rect rect = {x, y, w, h};
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    if (filled) SDL_RenderFillRect(r, &rect);
    else        SDL_RenderDrawRect(r, &rect);
}
 
void printStatus(const std::string& msg) {
    std::cout << "\r\033[K" << msg << std::flush;
}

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

SDL_Texture* loadAssetTexture(SDL_Renderer* renderer, const std::string& relativePath) {
    std::string path = assetPath(relativePath);
    SDL_Texture* texture = IMG_LoadTexture(renderer, path.c_str());
    if (!texture) {
        Logger::log(std::string("SDL texture load failed: ") + path + " - " + IMG_GetError(),
                    Logger::Level::WARNING);
    }
    return texture;
}

SDL_Texture* loadCharacterTexture(SDL_Renderer* renderer, const std::string& relativePath) {
    std::string path = assetPath(relativePath);
    SDL_Texture* texture = IMG_LoadTexture(renderer, path.c_str());
    if (!texture) {
        Logger::log(std::string("SDL character texture load failed: ") + path + " - " + IMG_GetError(),
                    Logger::Level::WARNING);
        return nullptr;
    }

    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    return texture;
}

TTF_Font* openFirstAvailableFont(std::initializer_list<const char*> paths, int size) {
    auto supportsVietnamese = [](TTF_Font* f) -> bool {
        if (!f) return false;

        
        
        constexpr Uint16 kRequired[] = {
            0x0110, 
            0x0111, 
            0x0103, 
            0x00E2, 
            0x00EA, 
            0x00F4, 
            0x01A1, 
            0x01B0, 
            0x1EA1, 
            0x1EC7, 
            0x1ED9, 
            0x1EEF  
        };

        for (Uint16 ch : kRequired) {
            if (TTF_GlyphIsProvided(f, ch) == 0) return false;
        }
        return true;
    };

    TTF_Font* firstLoaded = nullptr;
    for (const char* rawPath : paths) {
        if (!rawPath) continue;

        std::filesystem::path p(rawPath);
        std::string path;
        if (p.is_absolute() || (std::strlen(rawPath) > 1 && rawPath[1] == ':')) {
            path = rawPath;
        } else {
            path = assetPath(rawPath);
        }

        if (TTF_Font* loaded = TTF_OpenFont(path.c_str(), size)) {
            if (!firstLoaded) firstLoaded = loaded;

            if (supportsVietnamese(loaded)) {
                
                if (firstLoaded != loaded) {
                    TTF_CloseFont(firstLoaded);
                }
                return loaded;
            }

            
            if (loaded != firstLoaded) {
                TTF_CloseFont(loaded);
            }
        }
    }

    
    return firstLoaded;
}
 
}



/* ---------- Definitions ---------- */
SDLRenderer::SDLRenderer() : I_Renderer() {
    window   = nullptr;
    renderer = nullptr;
    backgroundTexture = nullptr;
    menuBackgroundTexture = nullptr;
    boardBackgroundTexture = nullptr;
    miniBoardBackgroundTexture = nullptr;
    titleCornerTexture = nullptr;
    daoCharacterTexture = nullptr;
    phatCharacterTexture = nullptr;
    daoPieceTexture = nullptr;
    phatPieceTexture = nullptr;
}


SDLRenderer::~SDLRenderer() {
}

void SDLRenderer::beginRenderFrame() {
    if (!renderer) return;

    Uint64 now = SDL_GetPerformanceCounter();
    renderFrameStartCounter = now;
    renderFrameActive = true;

    if (renderStatsStartCounter == 0) {
        renderStatsStartCounter = now;
        renderWindowStartCounter = now;
    }
}

void SDLRenderer::recordRenderedFrame(Uint64 frameStartCounter, Uint64 frameEndCounter) {
    Uint64 frequency = SDL_GetPerformanceFrequency();
    if (frequency == 0 || frameEndCounter < frameStartCounter) return;

    if (renderStatsStartCounter == 0) {
        renderStatsStartCounter = frameStartCounter;
    }
    if (renderWindowStartCounter == 0) {
        renderWindowStartCounter = frameStartCounter;
    }

    double frameSeconds =
        static_cast<double>(frameEndCounter - frameStartCounter) / static_cast<double>(frequency);

    ++renderFrameCount;
    ++renderWindowFrameCount;
    renderTotalFrameSeconds += frameSeconds;
    renderWindowFrameSeconds += frameSeconds;
    renderMaxFrameSeconds = std::max(renderMaxFrameSeconds, frameSeconds);
    renderWindowMaxFrameSeconds = std::max(renderWindowMaxFrameSeconds, frameSeconds);

    if (renderWindowFrameCount >= RENDER_STATS_LOG_INTERVAL_FRAMES) {
        logRenderStats(false);
    }
}

void SDLRenderer::logRenderStats(bool finalReport) {
    unsigned long long frames = finalReport ? renderFrameCount : renderWindowFrameCount;
    if (frames == 0) return;

    Uint64 now = SDL_GetPerformanceCounter();
    Uint64 start = finalReport ? renderStatsStartCounter : renderWindowStartCounter;
    Uint64 frequency = SDL_GetPerformanceFrequency();
    if (frequency == 0 || start == 0 || now <= start) return;

    double elapsedSeconds = static_cast<double>(now - start) / static_cast<double>(frequency);
    double frameSeconds = finalReport ? renderTotalFrameSeconds : renderWindowFrameSeconds;
    double maxFrameSeconds = finalReport ? renderMaxFrameSeconds : renderWindowMaxFrameSeconds;
    double avgFps = static_cast<double>(frames) / elapsedSeconds;
    double avgFrameMs = frameSeconds * 1000.0 / static_cast<double>(frames);
    double maxFrameMs = maxFrameSeconds * 1000.0;

    Logger::log(
        std::format("[SDLRenderer] {}: frames={}, avg FPS={:.2f}, avg frame={:.3f}ms, max frame={:.3f}ms, elapsed={:.3f}s",
                    finalReport ? "render summary" : "render stats",
                    frames,
                    avgFps,
                    avgFrameMs,
                    maxFrameMs,
                    elapsedSeconds),
        finalReport ? Logger::Level::INFO : Logger::Level::DEBUG);

    if (!finalReport) {
        renderWindowFrameCount = 0;
        renderWindowFrameSeconds = 0.0;
        renderWindowMaxFrameSeconds = 0.0;
        renderWindowStartCounter = now;
    }
}


/**
 * Mô tả: Khởi tạo SDL, window và renderer.
 * Đầu vào: config - cấu hình màn hình và layout.
 * Đầu ra: Không.
 * Tác dụng phụ:
 *   - Khởi tạo SDL subsystem.
 *   - Tạo window và renderer.
 *   - Thiết lập chế độ blend.
 * NOTE: Phải gọi trước khi render.
 */
void SDLRenderer::init(const RunConfig& config) {
    screenW  = config.screenWidth;
    screenH  = config.screenHeight;
    padding  = config.boardPadding;
    renderFrameStartCounter = 0;
    renderLastPresentCounter = 0;
    renderStatsStartCounter = 0;
    renderWindowStartCounter = 0;
    renderFrameCount = 0;
    renderWindowFrameCount = 0;
    renderTotalFrameSeconds = 0.0;
    renderWindowFrameSeconds = 0.0;
    renderMaxFrameSeconds = 0.0;
    renderWindowMaxFrameSeconds = 0.0;
    renderFrameActive = false;
 
    SDL_Init(SDL_INIT_VIDEO);
    IMG_Init(IMG_INIT_PNG);
    TTF_Init();
    SDLAudio::init();
    SDLAudio::setVolumes(audioMasterVolume,
                         audioCharacterVolume,
                         audioGameVolume,
                         audioMusicVolume);
    SDLAudio::playMenuMusic();
 
    window = SDL_CreateWindow(
        "PPLLT - Tic-Tac-Toe",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        screenW,
        screenH,
        SDL_WINDOW_SHOWN);
 
    renderer = SDL_CreateRenderer(
        window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
 
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_RenderSetLogicalSize(renderer, screenW, screenH);

    backgroundTexture = loadAssetTexture(renderer, "background/bg_nen.png");
    menuBackgroundTexture = loadAssetTexture(renderer, "background/menu.png");
    boardBackgroundTexture = loadAssetTexture(renderer, "background/g_banco.png");
    miniBoardBackgroundTexture = loadAssetTexture(renderer, "background/bg_bancomn.png");
    titleCornerTexture = loadAssetTexture(renderer, "background/g_nen.png");
    daoCharacterTexture = loadCharacterTexture(renderer, "nv_dao/nv_dao.png");
    phatCharacterTexture = loadCharacterTexture(renderer, "nv_phat/nv_phat.png");
    daoPieceTexture = loadCharacterTexture(renderer, "nv_dao/bg_dao.png");
    phatPieceTexture = loadCharacterTexture(renderer, "nv_phat/bg_phat.png");

    titleFont = openFirstAvailableFont({
        "font/Tieu_de.ttf",
        "Tieu_de.ttf",
        "font/Co_ban.otf",
        "Co_ban.otf",
        "C:/Windows/Fonts/tahomabd.ttf",
        "C:/Windows/Fonts/arialbd.ttf",
        "C:/Windows/Fonts/tahoma.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/times.ttf"}, 84);
    subtitleFont = openFirstAvailableFont({
        "font/Tieu_de.ttf",
        "Tieu_de.ttf",
        "font/Co_ban.otf",
        "Co_ban.otf",
        "C:/Windows/Fonts/tahoma.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/times.ttf"}, 30);
    font = openFirstAvailableFont({
        "font/Co_ban.otf",
        "Co_ban.otf",
        "C:/Windows/Fonts/tahoma.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/times.ttf"}, 24);
    fontLarge = openFirstAvailableFont({
        "font/Co_ban.otf",
        "Co_ban.otf",
        "C:/Windows/Fonts/tahomabd.ttf",
        "C:/Windows/Fonts/arialbd.ttf",
        "C:/Windows/Fonts/tahoma.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/times.ttf"}, 36);

    if (!titleFont || !subtitleFont || !font || !fontLarge) {
        Logger::log(std::string("SDL font load fallback failed: ") + TTF_GetError(),
                    Logger::Level::WARNING);
    }
}

int SDLRenderer::getCellSize(int size) const {
    int availW = screenW - 2 * padding;
    int availH = screenH - STATUS_BAR_H - 2 * padding;
    int area   = std::min(availW, availH);
    return area / size;
}

int SDLRenderer::boardOriginX(int size) const {
    int totalW = getCellSize(size) * size;
    return (screenW - totalW) / 2;
}

int SDLRenderer::boardOriginY(int size) const {
    int totalH = getCellSize(size) * size;
    return (screenH - STATUS_BAR_H - totalH) / 2;
}


/**
 * Mô tả: Xóa toàn bộ nội dung màn hình (background tối).
 * Đầu vào: Không.
 * Đầu ra: Không.
 * Tác dụng phụ: Reset frame hiện tại.
 */
void SDLRenderer::clearScreen() {
    beginRenderFrame();
    SDL_SetRenderDrawColor(renderer,
        COLOR_BG.r, COLOR_BG.g, COLOR_BG.b, COLOR_BG.a);
    SDL_RenderClear(renderer);
    drawBackground();
}


/**
 * Mô tả: Hiển thị frame đã render lên màn hình.
 * Đầu vào: Không.
 * Đầu ra: Không.
 * Tác dụng phụ: Swap buffer để hiển thị nội dung.
 */
void SDLRenderer::renderPresent() {
    Uint64 frameStart = renderFrameActive
        ? renderFrameStartCounter
        : (renderLastPresentCounter != 0 ? renderLastPresentCounter : SDL_GetPerformanceCounter());

    SDL_RenderPresent(renderer);
    Uint64 frameEnd = SDL_GetPerformanceCounter();

    recordRenderedFrame(frameStart, frameEnd);
    renderFrameActive = false;
    renderLastPresentCounter = frameEnd;
}


/**
 * Mô tả: Vẽ hình chữ nhật lên renderer.
 * Đầu vào:
 *   - x, y: tọa độ.
 *   - w, h: kích thước.
 *   - color: màu sắc.
 *   - filled: true nếu fill, false nếu vẽ viền.
 * Đầu ra: Không.
 * Tác dụng phụ: Vẽ trực tiếp lên renderer.
 */
void SDLRenderer::drawRect(int x, int y, int w, int h, SDL_Color color, bool filled) {
    ::drawRect(renderer, x, y, w, h, color, filled);
}

void SDLRenderer::drawText(const std::string& text, int x, int y,
                            SDL_Color color, bool large) {
    TTF_Font* f = large ? fontLarge : font;
    if (!f) {
        std::cout << text << "\n";
        return;
    }
    SDL_Surface* surf = TTF_RenderUTF8_Blended(f, text.c_str(), color);
    if (!surf) return;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    if (tex) {
        SDL_Rect dst = {x, y, surf->w, surf->h};
        SDL_RenderCopy(renderer, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);
    }
    SDL_FreeSurface(surf);
}

void SDLRenderer::drawTextCentered(const std::string& text, int centerX, int y,
                                   SDL_Color color, TTF_Font* customFont) {
    TTF_Font* f = customFont ? customFont : font;
    if (!f) return;

    int w = 0;
    int h = 0;
    if (TTF_SizeUTF8(f, text.c_str(), &w, &h) != 0) return;
    (void)h;

    SDL_Surface* surf = TTF_RenderUTF8_Blended(f, text.c_str(), color);
    if (!surf) return;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    if (tex) {
        SDL_Rect dst = {centerX - w / 2, y, surf->w, surf->h};
        SDL_RenderCopy(renderer, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);
    }
    SDL_FreeSurface(surf);
}

void SDLRenderer::drawTextOutlinedCentered(const std::string& text, int centerX, int y,
                                           SDL_Color fill, SDL_Color outline,
                                           TTF_Font* customFont) {
    constexpr int OUTLINE_OFFSET = 2;
    for (int dx = -OUTLINE_OFFSET; dx <= OUTLINE_OFFSET; ++dx) {
        for (int dy = -OUTLINE_OFFSET; dy <= OUTLINE_OFFSET; ++dy) {
            if (dx == 0 && dy == 0) continue;
            drawTextCentered(text, centerX + dx, y + dy, outline, customFont);
        }
    }
    drawTextCentered(text, centerX, y, fill, customFont);
}

int SDLRenderer::measureTextWidth(const std::string& text, TTF_Font* customFont) const {
    TTF_Font* f = customFont ? customFont : font;
    if (!f) return static_cast<int>(text.size()) * 12;

    int w = 0;
    int h = 0;
    if (TTF_SizeUTF8(f, text.c_str(), &w, &h) != 0) {
        return static_cast<int>(text.size()) * 12;
    }
    return w;
}

int SDLRenderer::measureTextHeight(TTF_Font* customFont) const {
    TTF_Font* f = customFont ? customFont : font;
    if (!f) return 24;
    return TTF_FontHeight(f);
}

void SDLRenderer::drawBackground() {
    SDL_Texture* texture = backgroundTexture ? backgroundTexture : menuBackgroundTexture;
    if (!texture) return;

    SDL_Rect dst = {0, 0, screenW, screenH};
    SDL_RenderCopy(renderer, texture, nullptr, &dst);
}

void SDLRenderer::drawMenuButton(const std::string& label, int x, int y, int w, int h) {
    SDL_Color fill = {245, 238, 219, 230};
    SDL_Color border = {34, 34, 34, 255};
    SDL_Color shadow = {0, 0, 0, 80};
    SDL_Color textColor = {20, 20, 20, 255};

    ::drawRect(renderer, x + 5, y + 7, w, h, shadow, true);
    ::drawRect(renderer, x, y, w, h, fill, true);
    ::drawRect(renderer, x, y, w, h, border, false);
    drawTextCentered(label, x + w / 2, y + 18, textColor, fontLarge ? fontLarge : font);
}

void SDLRenderer::drawOkButton(int x, int y, int w, int h) {
    ::drawRect(renderer, x, y, w, h, {0, 0, 0, 235}, true);
    ::drawRect(renderer, x, y, w, h, {255, 255, 255, 220}, false);
    drawTextCentered("OK / Enter", x + w / 2, y + 10,
                     {255, 255, 255, 255}, fontLarge ? fontLarge : font);
}

void SDLRenderer::drawTextureFit(SDL_Texture* texture,
                                 const SDL_Rect& bounds,
                                 Uint8 alpha,
                                 double angle) {
    if (!texture || bounds.w <= 0 || bounds.h <= 0) return;

    int textureW = 0;
    int textureH = 0;
    if (SDL_QueryTexture(texture, nullptr, nullptr, &textureW, &textureH) != 0 ||
        textureW <= 0 || textureH <= 0) {
        return;
    }

    float scale = std::min(static_cast<float>(bounds.w) / static_cast<float>(textureW),
                           static_cast<float>(bounds.h) / static_cast<float>(textureH));
    SDL_Rect dst;
    dst.w = static_cast<int>(static_cast<float>(textureW) * scale);
    dst.h = static_cast<int>(static_cast<float>(textureH) * scale);
    dst.x = bounds.x + (bounds.w - dst.w) / 2;
    dst.y = bounds.y + bounds.h - dst.h;

    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    SDL_SetTextureAlphaMod(texture, alpha);
    SDL_RenderCopyEx(renderer, texture, nullptr, &dst, angle, nullptr, SDL_FLIP_NONE);
    SDL_SetTextureAlphaMod(texture, 255);
}

void SDLRenderer::drawPiece(char symbol, const SDL_Rect& bounds, Uint8 alpha, double angle) {
    SDL_Texture* texture = nullptr;
    if (symbol == 'X') {
        texture = daoPieceTexture;
    } else if (symbol == 'O') {
        texture = phatPieceTexture;
    }

    if (texture) {
        drawTextureFit(texture, bounds, alpha, angle);
        return;
    }

    int pad = std::max(4, bounds.w / 6);
    if (symbol == 'X') {
        drawThickLine(renderer,
                      bounds.x + pad,
                      bounds.y + pad,
                      bounds.x + bounds.w - pad,
                      bounds.y + bounds.h - pad,
                      STROKE,
                      COLOR_X);
        drawThickLine(renderer,
                      bounds.x + bounds.w - pad,
                      bounds.y + pad,
                      bounds.x + pad,
                      bounds.y + bounds.h - pad,
                      STROKE,
                      COLOR_X);
    } else if (symbol == 'O') {
        int radius = bounds.w / 2 - pad;
        if (radius > 0) {
            drawCircle(renderer,
                       bounds.x + bounds.w / 2,
                       bounds.y + bounds.h / 2,
                       radius,
                       STROKE,
                       COLOR_O);
        }
    }
}

void SDLRenderer::drawActorLine(int centerX,
                                int y,
                                int maxWidth,
                                const int player,
                                const bool is_bot,
                                const std::string& suffix,
                                SDL_Color textColor) {
    if (player == NO_CONTEXT) {
        drawTextCentered(suffix, centerX, y, textColor, font);
        return;
    }

    std::string actorName = (player == 0) ? "Đạo" : "Phật";
    std::string role = (is_bot ? "Bot " : "Người chơi ") + std::to_string(player + 1);
    std::string leftText = actorName + "(";
    std::string rightText = " - " + role + ")" + suffix;
    char symbol = (player == 0) ? 'X' : 'O';

    int textH = measureTextHeight(font);
    int iconSize = std::max(18, std::min(28, textH + 2));
    int gap = 6;
    int totalW = measureTextWidth(leftText, font) + iconSize +
                 measureTextWidth(rightText, font) + gap * 2;

    if (totalW > maxWidth) {
        rightText = " - " + role + ")" + suffix;
        totalW = measureTextWidth(leftText, font) + iconSize +
                 measureTextWidth(rightText, font) + gap * 2;
    }

    int x = centerX - totalW / 2;
    drawText(leftText, x, y, textColor, false);
    x += measureTextWidth(leftText, font) + gap;

    SDL_Rect iconRect = {
        x,
        y + (textH - iconSize) / 2,
        iconSize,
        iconSize
    };
    drawPiece(symbol, iconRect);
    x += iconSize + gap;

    drawText(rightText, x, y, textColor, false);
}

void SDLRenderer::drawStatusPanel(const std::string& message,
                                  SDL_Color textColor,
                                  int offsetX,
                                  int offsetY) {
    int panelX = 34 + offsetX;
    int panelY = screenH - STATUS_BAR_H + 4 + offsetY;
    int panelW = screenW - 68;
    int panelH = STATUS_BAR_H - 8;

    ::drawRect(renderer, panelX, panelY, panelW, panelH,
               {0, 0, 0, 175}, true);
    ::drawRect(renderer, panelX, panelY, panelW, panelH,
               {255, 255, 255, 215}, false);

    int textY = panelY + (panelH - measureTextHeight(font)) / 2;
    drawTextCentered(message,
                     panelX + panelW / 2,
                     textY,
                     textColor,
                     font);
}

void SDLRenderer::drawActorStatusPanel(const int player,
                                       const bool is_bot,
                                       const std::string& suffix,
                                       SDL_Color textColor,
                                       int offsetX,
                                       int offsetY) {
    int panelX = 34 + offsetX;
    int panelY = screenH - STATUS_BAR_H + 4 + offsetY;
    int panelW = screenW - 68;
    int panelH = STATUS_BAR_H - 8;

    ::drawRect(renderer, panelX, panelY, panelW, panelH,
               {0, 0, 0, 175}, true);
    ::drawRect(renderer, panelX, panelY, panelW, panelH,
               {255, 255, 255, 215}, false);

    int textY = panelY + (panelH - measureTextHeight(font)) / 2;
    drawActorLine(panelX + panelW / 2,
                  textY,
                  panelW - 24,
                  player,
                  is_bot,
                  suffix,
                  textColor);
}

void SDLRenderer::drawMoveBanner(const int row,
                                 const int col,
                                 const int player,
                                 const bool is_bot,
                                 int offsetX,
                                 int offsetY) {
    int cell = getCellSize(boardCachedSize);
    int origY = boardOriginY(boardCachedSize) + offsetY;
    int boardArea = cell * boardCachedSize;
    int bannerH = 34;
    int bannerW = std::min(screenW - 80, boardArea + 260);
    int bannerX = (screenW - bannerW) / 2 + offsetX;
    int bannerY = std::max(8, origY - bannerH - 12);

    ::drawRect(renderer, bannerX, bannerY, bannerW, bannerH,
               {185, 185, 185, 215}, true);
    ::drawRect(renderer, bannerX, bannerY, bannerW, bannerH,
               {25, 25, 25, 180}, false);

    std::string suffix = std::format(" di chuyển đến Hàng {}, Cột {}", row, col);
    int textY = bannerY + (bannerH - measureTextHeight(font)) / 2;
    drawActorLine(bannerX + bannerW / 2,
                  textY,
                  bannerW - 24,
                  player,
                  is_bot,
                  suffix,
                  {0, 0, 0, 255});
}

void SDLRenderer::applyAudioSettingsContext(int context) {
    if (context != NO_CONTEXT) {
        constexpr int BASE = 101;
        audioMasterVolume = context / (BASE * BASE * BASE);
        audioCharacterVolume = (context / (BASE * BASE)) % BASE;
        audioGameVolume = (context / BASE) % BASE;
        audioMusicVolume = context % BASE;
    }

    SDLAudio::setVolumes(audioMasterVolume,
                         audioCharacterVolume,
                         audioGameVolume,
                         audioMusicVolume);
    SDLAudio::playMusic();
}

void SDLRenderer::drawBoardCharacters(int boardX,
                                      int boardY,
                                      int boardArea,
                                      int activePlayer,
                                      double activePieceAngle,
                                      float activeCharacterScale,
                                      int shakeX,
                                      int shakeY) {
    int sideGap = 8;
    int sideW = std::max(0, (screenW - boardArea) / 2 - sideGap * 2);
    int portraitW = std::min(330, sideW);
    int portraitH = std::min(screenH - STATUS_BAR_H - 20, boardArea + 170);
    if (portraitW <= 0 || portraitH <= 0) return;

    int portraitY = std::max(20, boardY + boardArea - portraitH + 30);
    SDL_Rect leftBounds = {
        std::max(20, boardX - sideGap - portraitW),
        portraitY,
        portraitW,
        portraitH
    };
    SDL_Rect rightBounds = {
        std::min(screenW - portraitW - 20, boardX + boardArea + sideGap),
        portraitY,
        portraitW,
        portraitH
    };

    auto scaleFromFeet = [](SDL_Rect bounds, float scale, int offsetX, int offsetY) {
        int centerX = bounds.x + bounds.w / 2;
        int footY = bounds.y + bounds.h;
        SDL_Rect scaled;
        scaled.w = static_cast<int>(static_cast<float>(bounds.w) * scale);
        scaled.h = static_cast<int>(static_cast<float>(bounds.h) * scale);
        scaled.x = centerX - scaled.w / 2 + offsetX;
        scaled.y = footY - scaled.h + offsetY;
        return scaled;
    };

    bool phatActive = activePlayer == 1;
    bool daoActive = activePlayer == 0;
    if (phatActive) {
        leftBounds = scaleFromFeet(leftBounds, activeCharacterScale, shakeX, shakeY);
    }
    if (daoActive) {
        rightBounds = scaleFromFeet(rightBounds, activeCharacterScale, shakeX, shakeY);
    }

    constexpr float MAX_TURN_CHARACTER_SCALE = 1.5f;
    constexpr float IDLE_HALO_CENTER_FACTOR = 0.50f;
    constexpr float PHAT_ACTIVE_HALO_CENTER_FACTOR = 0.47f;
    constexpr float DAO_ACTIVE_HALO_CENTER_FACTOR = 0.44f;
    auto activeAmount = [&](bool active) {
        if (!active) return 0.0f;
        return std::clamp((activeCharacterScale - 1.0f) / (MAX_TURN_CHARACTER_SCALE - 1.0f),
                          0.0f,
                          1.0f);
    };
    auto lerp = [](float from, float to, float t) {
        return from + (to - from) * t;
    };

    float leftHaloProgress = activeAmount(phatActive);
    float rightHaloProgress = activeAmount(daoActive);
    int baseHaloSize = std::min(175, std::max(110, portraitW * 2 / 3));
    int leftHaloSize = static_cast<int>(static_cast<float>(baseHaloSize) *
                                        (1.0f + 0.5f * leftHaloProgress));
    int rightHaloSize = static_cast<int>(static_cast<float>(baseHaloSize) *
                                         (1.0f + 0.5f * rightHaloProgress));
    float leftHaloCenterFactor = lerp(IDLE_HALO_CENTER_FACTOR,
                                      PHAT_ACTIVE_HALO_CENTER_FACTOR,
                                      leftHaloProgress);
    float rightHaloCenterFactor = lerp(IDLE_HALO_CENTER_FACTOR,
                                       DAO_ACTIVE_HALO_CENTER_FACTOR,
                                       rightHaloProgress);
    int haloDownOffset = baseHaloSize / 3;
    auto haloTop = [](const SDL_Rect& bounds,
                      int haloSize,
                      float centerFactor,
                      int downOffset,
                      bool active) {
        int rawTop = bounds.y + static_cast<int>(bounds.h * centerFactor) -
                     haloSize / 2 + downOffset;
        return active ? rawTop : std::max(20, rawTop);
    };
    SDL_Rect leftHalo = {
        leftBounds.x + (leftBounds.w - leftHaloSize) / 2,
        haloTop(leftBounds, leftHaloSize, leftHaloCenterFactor, haloDownOffset, phatActive),
        leftHaloSize,
        leftHaloSize
    };
    SDL_Rect rightHalo = {
        rightBounds.x + (rightBounds.w - rightHaloSize) / 2,
        haloTop(rightBounds, rightHaloSize, rightHaloCenterFactor, haloDownOffset, daoActive),
        rightHaloSize,
        rightHaloSize
    };

    drawPiece('O', leftHalo, 175, phatActive ? activePieceAngle : 0.0);
    drawPiece('X', rightHalo, 175, daoActive ? activePieceAngle : 0.0);
    drawTextureFit(phatCharacterTexture, leftBounds);
    drawTextureFit(daoCharacterTexture, rightBounds);
}

void SDLRenderer::drawMiniBoardPreview(int boardSize, int goal, int x, int y, int area) {
    if (boardSize < BOARD_N_MIN) boardSize = BOARD_N_MIN;
    if (boardSize > BOARD_N_MAX) boardSize = BOARD_N_MAX;
    if (goal < 0) goal = 0;
    if (goal > boardSize) goal = boardSize;

    int cell = area / boardSize;
    int boardArea = cell * boardSize;
    int originX = x + (area - boardArea) / 2;
    int originY = y + (area - boardArea) / 2;

    ::drawRect(renderer, x - 12, y - 12, area + 24, area + 24,
               {0, 0, 0, 180}, true);
    ::drawRect(renderer, x - 12, y - 12, area + 24, area + 24,
               {255, 255, 255, 120}, false);

    SDL_Rect previewBounds = {originX, originY, boardArea, boardArea};
    if (miniBoardBackgroundTexture) {
        SDL_RenderCopy(renderer, miniBoardBackgroundTexture, nullptr, &previewBounds);
    } else {
        ::drawRect(renderer, originX, originY, boardArea, boardArea,
                   {225, 225, 225, 210}, true);
    }

    for (int r = 0; r < boardSize; ++r) {
        for (int c = 0; c < boardSize; ++c) {
            SDL_Color shade = ((r + c) % 2 == 0)
                ? SDL_Color{255, 255, 255, 42}
                : SDL_Color{0, 0, 0, 34};
            ::drawRect(renderer,
                       originX + c * cell,
                       originY + r * cell,
                       cell,
                       cell,
                       shade,
                       true);
        }
    }

    for (int i = 0; i <= boardSize; ++i) {
        SDL_Color line = {235, 235, 235, 150};
        ::drawRect(renderer, originX + i * cell, originY, 2, boardArea, line, true);
        ::drawRect(renderer, originX, originY + i * cell, boardArea, 2, line, true);
    }

    if (goal > 0) {
        auto highlightCell = [&](int row, int col, SDL_Color color) {
            if (row < 0 || row >= boardSize || col < 0 || col >= boardSize) return;
            ::drawRect(renderer,
                       originX + col * cell + 2,
                       originY + row * cell + 2,
                       cell - 4,
                       cell - 4,
                       color,
                       true);
        };

        int center = boardSize / 2;
        int start = std::max(0, (boardSize - goal) / 2);
        for (int i = 0; i < goal; ++i) {
            highlightCell(center, start + i, {255, 215, 80, 185});
            highlightCell(start + i, center, {80, 210, 255, 150});
            highlightCell(start + i, start + i, {110, 255, 120, 150});
            highlightCell(start + i, boardSize - 1 - start - i, {255, 130, 80, 145});
        }
    }
}

void drawFadedLine(SDL_Renderer* r, int x1, int y1, int x2, int y2, int thickness, SDL_Color c) {
    int half = thickness / 2;
    constexpr float FADE_PORTION = 0.18f;

    if (x1 == x2) {
        int yStart = std::min(y1, y2);
        int yEnd = std::max(y1, y2);
        int length = std::max(1, yEnd - yStart);
        for (int y = yStart; y <= yEnd; ++y) {
            float t = static_cast<float>(y - yStart) / static_cast<float>(length);
            float edge = std::min(t, 1.0f - t);
            float fade = std::min(1.0f, edge / FADE_PORTION);
            SDL_Color segment = c;
            segment.a = static_cast<Uint8>(static_cast<float>(c.a) * fade);
            drawRect(r, x1 - half, y, thickness, 1, segment, true);
        }
        return;
    }

    if (y1 == y2) {
        int xStart = std::min(x1, x2);
        int xEnd = std::max(x1, x2);
        int length = std::max(1, xEnd - xStart);
        for (int x = xStart; x <= xEnd; ++x) {
            float t = static_cast<float>(x - xStart) / static_cast<float>(length);
            float edge = std::min(t, 1.0f - t);
            float fade = std::min(1.0f, edge / FADE_PORTION);
            SDL_Color segment = c;
            segment.a = static_cast<Uint8>(static_cast<float>(c.a) * fade);
            drawRect(r, x, y1 - half, 1, thickness, segment, true);
        }
        return;
    }

    drawThickLine(r, x1, y1, x2, y2, thickness, c);
}

void SDLRenderer::drawNumberSetupMenu(const std::string& title,
                                      int value,
                                      int minValue,
                                      int maxValue,
                                      int boardSize,
                                      bool showGoal) {
    int cx = screenW / 2;
    int panelW = 900;
    int panelH = 590;
    int panelX = (screenW - panelW) / 2;
    int panelY = (screenH - panelH) / 2;

    ::drawRect(renderer, panelX, panelY, panelW, panelH, {0, 0, 0, 155}, true);
    ::drawRect(renderer, panelX, panelY, panelW, panelH, {255, 255, 255, 110}, false);

    drawTextOutlinedCentered(title, cx, panelY + 38,
                             {255, 255, 255, 255},
                             {0, 0, 0, 255},
                             fontLarge ? fontLarge : font);

    int controlY = 455;
    ::drawRect(renderer, cx - 278, controlY, 58, 64, {0, 0, 0, 255}, true);
    ::drawRect(renderer, cx + 220, controlY, 58, 64, {0, 0, 0, 255}, true);
    ::drawRect(renderer, cx - 278, controlY, 58, 64, {255, 255, 255, 220}, false);
    ::drawRect(renderer, cx + 220, controlY, 58, 64, {255, 255, 255, 220}, false);
    drawTextCentered("-", cx - 249, controlY + 10,
                     {255, 255, 255, 255}, fontLarge ? fontLarge : font);
    drawTextCentered("+", cx + 249, controlY + 10,
                     {255, 255, 255, 255}, fontLarge ? fontLarge : font);

    ::drawRect(renderer, cx - 190, controlY - 10, 380, 76, {0, 0, 0, 255}, true);
    ::drawRect(renderer, cx - 190, controlY - 10, 380, 76, {255, 255, 255, 255}, false);
    drawTextCentered(std::to_string(value), cx, controlY - 4,
                     {255, 255, 255, 255}, fontLarge ? fontLarge : font);

    std::string range = "Khoảng giá trị: " + std::to_string(minValue) +
                        " - " + std::to_string(maxValue);
    drawTextCentered(range, cx, controlY + 38, {190, 190, 190, 255}, font);
    drawOkButton(cx - 90, 545, 180, 54);

    int previewBoardSize = showGoal ? boardSize : value;
    int previewGoal = showGoal ? value : 0;
    drawMiniBoardPreview(previewBoardSize, previewGoal, cx - 130, panelY + 112, 260);
}

void SDLRenderer::drawBotLevelMenu(const std::string& title, int selectedLevel) {
    int cx = screenW / 2;
    int panelW = 720;
    int panelH = 430;
    int panelX = (screenW - panelW) / 2;
    int panelY = (screenH - panelH) / 2;

    ::drawRect(renderer, panelX, panelY, panelW, panelH, {0, 0, 0, 155}, true);
    ::drawRect(renderer, panelX, panelY, panelW, panelH, {255, 255, 255, 110}, false);
    drawTextOutlinedCentered(title, cx, panelY + 38,
                             {255, 255, 255, 255},
                             {0, 0, 0, 255},
                             fontLarge ? fontLarge : font);

    const char* labels[3] = {
        "(1) Dễ",
        "(2) Trung bình",
        "(3) Khó"
    };
    const char* hints[3] = {
        "Đi ngẫu nhiên, ưu tiên an toàn",
        "Chặn các nước nguy hiểm",
        "Đánh giá thế cờ nâng cao"
    };

    for (int i = 0; i < 3; ++i) {
        int x = cx - 270;
        int y = 250 + i * 78;
        SDL_Color border = (selectedLevel == i + 1)
            ? SDL_Color{255, 215, 80, 255}
            : SDL_Color{255, 255, 255, 185};
        ::drawRect(renderer, x, y, 540, 62, {0, 0, 0, 225}, true);
        ::drawRect(renderer, x, y, 540, 62, border, false);
        drawText(labels[i], x + 24, y + 9, {255, 255, 255, 255}, false);
        drawText(hints[i], x + 205, y + 9, {220, 220, 220, 255}, false);
    }

    int inputW = 260;
    int inputY = 470;
    int inputH = std::max(26, std::min(32, 505 - inputY - 4));
    int inputX = cx - inputW / 2;
    bool hasSelection = selectedLevel >= 1 && selectedLevel <= 3;
    SDL_Color inputBorder = hasSelection ? SDL_Color{255, 215, 80, 230}
                                         : SDL_Color{255, 255, 255, 185};
    ::drawRect(renderer, inputX, inputY, inputW, inputH, {0, 0, 0, 255}, true);
    ::drawRect(renderer, inputX, inputY, inputW, inputH, inputBorder, false);
    if (hasSelection) {
        drawTextCentered(std::to_string(selectedLevel), cx, inputY + 4,
                         {255, 255, 255, 255}, fontLarge ? fontLarge : font);
    } else {
        drawTextCentered("1-3", cx, inputY + 6,
                         {170, 170, 170, 255}, font);
    }

    drawOkButton(cx - 90, 505, 180, 54);
}


/**
 * Mô tả: Hiển thị menu lựa chọn.
 * Đầu vào: selectType, context.
 * Đầu ra: Không.
 * Tác dụng phụ: Vẽ UI lên màn hình.
 */
void SDLRenderer::showSelectMenu(SelectType selectType, int context) {
    
    if (selectType == SelectType::PLAYER_UI) {
        if (currentStatusPlayer != NO_CONTEXT) {
            drawActorStatusPanel(currentStatusPlayer,
                                 currentStatusIsBot,
                                 " đến lượt...",
                                 {255, 255, 255, 255});
        } else {
            drawStatusPanel("Nhấp vào bàn cờ để đặt quân",
                            {255, 255, 255, 255});
        }
        renderPresent();
        return;
    }

    inBoardScene = false;
    SDLAudio::playMenuMusic();
    clearScreen();

    if (selectType == SelectType::TITLE_UI) {
        int cx = screenW / 2;
        int titleY = screenH / 7;
        int buttonW = 380;
        int buttonH = 72;
        int buttonX = (screenW - buttonW) / 2;
        int firstButtonY = screenH / 2 + 38;

        drawTextOutlinedCentered("TIC-TAC-TOE", cx, titleY,
                                 {0, 0, 0, 255},
                                 {255, 255, 255, 255},
                                 titleFont ? titleFont : fontLarge);

        std::string version = "TIC-TAC-TOE Phiên bản " + VERSION;
        int versionW = 260;
        int versionH = 36;
        if (subtitleFont) {
            TTF_SizeUTF8(subtitleFont, version.c_str(), &versionW, &versionH);
        }
        ::drawRect(renderer, cx - versionW / 2 - 22, titleY + 96,
                   versionW + 44, versionH + 16,
                   {0, 0, 0, 95}, true);
        ::drawRect(renderer, cx - versionW / 2 - 22, titleY + 96,
                   versionW + 44, versionH + 16,
                   {255, 255, 255, 135}, false);
        drawTextOutlinedCentered(version, cx, titleY + 104,
                                 {255, 255, 255, 255},
                                 {0, 0, 0, 255},
                                 subtitleFont ? subtitleFont : font);

        drawMenuButton("Bắt đầu", buttonX, firstButtonY, buttonW, buttonH);
        drawMenuButton("Cài đặt", buttonX, firstButtonY + 92, buttonW, buttonH);

        if (titleCornerTexture) {
            int cornerW = std::min(220, screenW / 5);
            int cornerH = cornerW;
            SDL_Rect cornerBounds = {
                28,
                screenH - cornerH - 28,
                cornerW,
                cornerH
            };
            drawTextureFit(titleCornerTexture, cornerBounds, 235);
        }

        std::string credit = "Được tạo bởi WenBai (wbai)";
        int creditW = 280;
        int creditH = 0;
        TTF_Font* creditFont = subtitleFont ? subtitleFont : font;
        if (creditFont) {
            TTF_SizeUTF8(creditFont, credit.c_str(), &creditW, &creditH);
        }
        int creditX = screenW - creditW - 24;
        int creditY = screenH - creditH - 22;
        ::drawRect(renderer, creditX - 12, creditY - 7,
                   creditW + 24, creditH + 14,
                   {0, 0, 0, 85}, true);
        ::drawRect(renderer, creditX - 12, creditY - 7,
                   creditW + 24, creditH + 14,
                   {255, 255, 255, 120}, false);
        drawTextOutlinedCentered(credit, creditX + creditW / 2, creditY,
                                 {255, 255, 255, 255},
                                 {0, 0, 0, 255},
                                 creditFont);

        renderPresent();
        return;
    }
 
    if (selectType != SelectType::SETTINGS_UI && menuBackgroundTexture) {
        SDL_Rect dst = {0, 0, screenW, screenH};
        SDL_RenderCopy(renderer, menuBackgroundTexture, nullptr, &dst);
    }

    int cx = screenW / 2;

    switch (selectType) {
        case SelectType::SETTINGS_UI: {
            applyAudioSettingsContext(context);
            int panelW = 620;
            int panelH = 560;
            int panelX = (screenW - panelW) / 2;
            int panelY = (screenH - panelH) / 2;
            ::drawRect(renderer, panelX, panelY, panelW, panelH,
                       {12, 12, 12, 210}, true);
            ::drawRect(renderer, panelX, panelY, panelW, panelH,
                       {255, 255, 255, 160}, false);

            drawTextCentered("Cài đặt trò chơi", cx, panelY + 34,
                             {255, 255, 255, 255}, fontLarge ? fontLarge : font);

            const char* extendedVolumeLabels[4] = {
                "Âm Thanh Tổng",
                "Âm Thanh Nhân Vật",
                "Âm Thanh Trò Chơi",
                "Nhạc Nền"
            };
            int volumes[4] = {
                audioMasterVolume,
                audioCharacterVolume,
                audioGameVolume,
                audioMusicVolume
            };
            for (int i = 0; i < 4; ++i) {
                int y = 224 + i * 68;
                ::drawRect(renderer, cx - 250, y - 10, 500, 58,
                           {255, 255, 255, 32}, true);
                ::drawRect(renderer, cx - 230, y, 54, 48,
                           {0, 0, 0, 255}, true);
                ::drawRect(renderer, cx + 176, y, 54, 48,
                           {0, 0, 0, 255}, true);
                ::drawRect(renderer, cx - 230, y, 54, 48,
                           {255, 255, 255, 190}, false);
                ::drawRect(renderer, cx + 176, y, 54, 48,
                           {255, 255, 255, 190}, false);
                drawTextCentered("-", cx - 203, y + 5,
                                 {255, 255, 255, 255}, fontLarge ? fontLarge : font);
                drawTextCentered("+", cx + 203, y + 5,
                                 {255, 255, 255, 255}, fontLarge ? fontLarge : font);
                drawText(extendedVolumeLabels[i], cx - 145, y + 12, {255, 255, 255, 255}, false);
                drawText(std::to_string(volumes[i]) + "%", cx + 95, y + 12, {255, 255, 255, 255}, false);
            }

            drawMenuButton("Quay lại", cx - 120, screenH - 150, 240, 58);
            break;
        }

        case SelectType::SIZE_UI:
            drawNumberSetupMenu("Chọn kích thước bàn cờ",
                                context == NO_CONTEXT ? BOARD_N_MIN : context,
                                BOARD_N_MIN,
                                BOARD_N_MAX,
                                context == NO_CONTEXT ? BOARD_N_MIN : context,
                                false);
            printStatus("[SDL] Select board size: ");
            break;
 
        case SelectType::GOAL_UI: {
            int maxG = BOARD_N_MAX;
            int goal = 3;
            if (context != NO_CONTEXT) {
                if (context > 100) {
                    goal = context / 100;
                    maxG = context % 100;
                } else {
                    maxG = context;
                }
            }
            drawNumberSetupMenu("Chọn mục tiêu thắng",
                                goal,
                                3,
                                maxG,
                                maxG,
                                true);
            printStatus("[SDL] Select win goal: ");
            break;
        }

        case SelectType::RULE_UI: {
            int typedInput = context;
            bool typedInvalid = false;
            if (typedInput >= 100) {
                typedInput -= 100;
                typedInvalid = true;
            }
            bool hasValidTypedInput = typedInput >= 1 && typedInput <= 3;

            int panelW = 620;
            int panelH = 430;
            int panelX = (screenW - panelW) / 2;
            int panelY = (screenH - panelH) / 2;
            ::drawRect(renderer, panelX, panelY, panelW, panelH,
                       {0, 0, 0, 155}, true);
            ::drawRect(renderer, panelX, panelY, panelW, panelH,
                       {255, 255, 255, 110}, false);
            drawTextOutlinedCentered("Chọn luật thắng", cx, panelY + 38,
                                     {255, 255, 255, 255},
                                     {0, 0, 0, 255},
                                     fontLarge ? fontLarge : font);

            const char* labels[3] = {
                "(1) NONE",
                "(2) OPEN_ONE",
                "(3) OPEN_TWO"
            };
            const char* hints[3] = {
                "Bỏ qua đầu mở",
                "Cần ít nhất 1 đầu mở",
                "Cần 2 đầu mở"
            };
            for (int i = 0; i < 3; ++i) {
                int x = cx - 210;
                int y = 250 + i * 78;
                ::drawRect(renderer, x, y, 420, 62, {0, 0, 0, 225}, true);
                ::drawRect(renderer, x, y, 420, 62,
                           hasValidTypedInput && typedInput == i + 1
                               ? SDL_Color{255, 215, 80, 255}
                               : SDL_Color{255, 255, 255, 185},
                           false);
                drawText(labels[i], x + 24, y + 9, {255, 255, 255, 255}, false);
                drawText(hints[i], x + 175, y + 9, {220, 220, 220, 255}, false);
            }

            int inputW = 260;
            int inputY = 470;
            int inputH = std::max(26, std::min(32, 505 - inputY - 4));
            int inputX = cx - inputW / 2;
            SDL_Color inputBorder = hasValidTypedInput ? SDL_Color{255, 215, 80, 230}
                                 : (typedInvalid ? SDL_Color{255, 70, 70, 230}
                                                 : SDL_Color{255, 255, 255, 185});
            ::drawRect(renderer, inputX, inputY, inputW, inputH, {0, 0, 0, 255}, true);
            ::drawRect(renderer, inputX, inputY, inputW, inputH, inputBorder, false);
            if (typedInput >= 0 && typedInput <= 9) {
                SDL_Color inputColor = typedInvalid ? SDL_Color{255, 70, 70, 255}
                                                    : SDL_Color{255, 255, 255, 255};
                drawTextCentered(std::to_string(typedInput), cx, inputY + 4,
                                 inputColor, fontLarge ? fontLarge : font);
            } else {
                drawTextCentered("1-3", cx, inputY + 6,
                                 {170, 170, 170, 255}, font);
            }
            drawOkButton(cx - 90, 505, 180, 54);
            printStatus("[SDL] Select win rule (1/2/3): ");
            break;
        }
 
        case SelectType::GAME_MODE_UI: {
            int typedInput = context;
            bool typedInvalid = false;
            if (typedInput >= 100) {
                typedInput -= 100;
                typedInvalid = true;
            }
            bool hasValidTypedInput = typedInput >= 1 && typedInput <= 3;

            int panelW = 980;
            int panelH = 420;
            int panelX = (screenW - panelW) / 2;
            int panelY = (screenH - panelH) / 2;
            ::drawRect(renderer, panelX, panelY, panelW, panelH,
                       {0, 0, 0, 150}, true);
            ::drawRect(renderer, panelX, panelY, panelW, panelH,
                       {255, 255, 255, 95}, false);
            drawTextOutlinedCentered("Chọn chế độ chơi", cx, panelY + 42,
                                     {255, 255, 255, 255},
                                     {0, 0, 0, 255},
                                     fontLarge ? fontLarge : font);

            const char* labels[3] = {
                "(1) Người vs Người",
                "(2) Người vs Bot",
                "(3) Bot vs Bot"
            };
            const char* descriptions[3] = {
                "Hai người chơi tại máy",
                "Chơi với máy",
                "Hai bot tự chơi"
            };
            int optionW = 260;
            int optionH = 86;
            int gap = 28;
            int totalW = optionW * 3 + gap * 2;
            int optionX = (screenW - totalW) / 2;
            for (int i = 0; i < 3; ++i) {
                int x = optionX + i * (optionW + gap);
                int y = 260;
                ::drawRect(renderer, x, y, optionW, optionH,
                           {0, 0, 0, 225}, true);
                ::drawRect(renderer, x, y, optionW, optionH,
                           hasValidTypedInput && typedInput == i + 1
                               ? SDL_Color{255, 215, 80, 255}
                               : SDL_Color{255, 255, 255, 190},
                           false);
                drawTextCentered(labels[i], x + optionW / 2, y + 14,
                                 {255, 255, 255, 255}, font);
                drawTextCentered(descriptions[i], x + optionW / 2, y + 48,
                                 {220, 220, 220, 255}, font);
            }

            ::drawRect(renderer, cx - 220, 430, 440, 64,
                       {0, 0, 0, 255}, true);
            ::drawRect(renderer, cx - 220, 430, 440, 64,
                       {255, 255, 255, 255}, false);
            if (typedInput >= 0 && typedInput <= 9) {
                SDL_Color inputColor = typedInvalid ? SDL_Color{255, 70, 70, 255}
                                                    : SDL_Color{255, 255, 255, 255};
                drawText(std::to_string(typedInput), cx - 202, 448,
                         inputColor, false);
                if (hasValidTypedInput) {
                    drawText(descriptions[typedInput - 1], cx - 155, 448,
                             {255, 255, 255, 255}, false);
                }
            } else {
                drawText("Nhập 1-3 rồi nhấn Enter", cx - 202, 448,
                         {170, 170, 170, 255}, false);
            }
            drawOkButton(cx + 245, 430, 170, 64);
            printStatus("[SDL] Select a mode by clicking or typing 1/2/3 then Enter: ");
            break;
        }
 
        case SelectType::BOT_LEVEL_UI:
            drawBotLevelMenu("Chọn độ khó Bot 2 (Phật - O)", context == NO_CONTEXT ? 0 : context);
            printStatus("[SDL] Select bot difficulty (1/2/3): ");
            break;
 
        case SelectType::MUL_BOT_LEVEL_UI: {
            int botIdx = 1;
            int selectedLevel = 0;
            if (context >= 100) {
                botIdx = ((context - 100) / 10) + 1;
                selectedLevel = (context - 100) % 10;
            } else if (context != NO_CONTEXT) {
                botIdx = context + 1;
            }
            std::string side = (botIdx == 1) ? "(Đạo - X)" : "(Phật - O)";
            drawBotLevelMenu("Chọn độ khó cho Bot " + std::to_string(botIdx) + " " + side,
                             selectedLevel);
            printStatus(std::string("[SDL] Bot ") + std::to_string(botIdx) + " difficulty (1/2/3): ");
            break;
        }
 
        default:
            break;
    }
 
    renderPresent();
    }


/**
 * Mô tả: Hiển thị thông báo lựa chọn không hợp lệ.
 * Đầu vào: selectType, context.
 * Đầu ra: Không.
 * Tác dụng phụ: Hiển thị thông báo lỗi.
 */
void SDLRenderer::showInvalidSelect(SelectType selectType, int context) {
    
    (void)context;

    if (selectType == SelectType::GAME_MODE_UI) {
        const int offsets[] = {-12, 12, -8, 8, 0};
        for (int offset : offsets) {
            showSelectMenu(SelectType::GAME_MODE_UI);
            ::drawRect(renderer, screenW / 2 - 220 + offset, 430, 440, 64,
                       {255, 60, 60, 255}, false);
            renderPresent();
            SDL_Delay(45);
        }
        drawTextCentered("Không hợp lệ, vui lòng thử lại.",
                         screenW / 2, 512,
                         {255, 70, 70, 255},
                         font);
        renderPresent();
        SDL_Delay(900);
        return;
    }

    drawStatusPanel("Không hợp lệ, vui lòng thử lại.",
                    {255, 70, 70, 255});
    renderPresent();
    SDL_Delay(800);
}


/**
 * Mô tả: Hiển thị thông báo lựa chọn hợp lệ.
 * Đầu vào: selectType, context.
 * Đầu ra: Không.
 * Tác dụng phụ: Hiển thị xác nhận.
 */
void SDLRenderer::showValidSelect(SelectType selectType, int context) {
    
    (void)selectType;
    (void)context;
 
    drawStatusPanel("Đã chọn!",
                    {80, 235, 120, 255});
    renderPresent();
    SDL_Delay(400);
}


void SDLRenderer::drawBoardFrame(const char board[][BOARD_N_MAX],
                                 const int size,
                                 int activePlayer,
                                 double activePieceAngle,
                                 float activeCharacterScale,
                                 int shakeX,
                                 int shakeY,
                                 int frameOffsetX,
                                 int frameOffsetY) {
    beginRenderFrame();
    SDL_SetRenderDrawColor(renderer, COLOR_BG.r, COLOR_BG.g, COLOR_BG.b, COLOR_BG.a);
    SDL_RenderClear(renderer);

    if (boardBackgroundTexture) {
        SDL_Rect dst = {frameOffsetX, frameOffsetY, screenW, screenH};
        SDL_RenderCopy(renderer, boardBackgroundTexture, nullptr, &dst);
    }
 
    int cell  = getCellSize(size);
    int origX = boardOriginX(size) + frameOffsetX;
    int origY = boardOriginY(size) + frameOffsetY;
    int boardArea = cell * size;
 
    drawBoardCharacters(origX,
                        origY,
                        boardArea,
                        activePlayer,
                        activePieceAngle,
                        activeCharacterScale,
                        shakeX,
                        shakeY);
 
    for (int i = 0; i <= size; ++i) {
        drawFadedLine(renderer,
                      origX + i * cell, origY,
                      origX + i * cell, origY + boardArea,
                      3,
                      COLOR_GRID);
        drawFadedLine(renderer,
                      origX, origY + i * cell,
                      origX + boardArea, origY + i * cell,
                      3,
                      COLOR_GRID);
    }
 
    
    for (int r = 0; r < size; ++r) {
        for (int c = 0; c < size; ++c) {
            char sym = board[r][c];

            if (sym == 'X' || sym == 'O') {
                int piecePad = std::max(3, static_cast<int>(cell * SYMBOL_PADDING));
                SDL_Rect pieceBounds = {
                    origX + c * cell + piecePad,
                    origY + r * cell + piecePad,
                    cell - 2 * piecePad,
                    cell - 2 * piecePad
                };
                drawPiece(sym, pieceBounds);
            }
        }
    }

    if (hasMoveBanner) {
        drawMoveBanner(bannerRow,
                       bannerCol,
                       bannerPlayer,
                       bannerIsBot,
                       frameOffsetX,
                       frameOffsetY);
    }
}

/**
 * Mô tả: Vẽ bàn cờ lên màn hình.
 * Đầu vào: board, size.
 * Đầu ra: Không.
 * Tác dụng phụ: Render grid và ký hiệu.
 */
void SDLRenderer::displayBoard(const char board[][BOARD_N_MAX], const int size) {
    
    if (!inBoardScene) {
        SDLAudio::playStart();
        SDLAudio::playBoardMusic();
        inBoardScene = true;
    }

    boardCachedSize = size;
    activeTurnPlayer = NO_CONTEXT;
    turnGrowProgress = 0.0f;
    currentTurnCharacterScale = 1.0f;
    for (int r = 0; r < BOARD_N_MAX; ++r) {
        for (int c = 0; c < BOARD_N_MAX; ++c) {
            boardCache[r][c] = board[r][c];
        }
    }

    drawBoardFrame(boardCache, size);
    renderPresent();
}


/**
 * Mô tả: Hiển thị nước đi vừa thực hiện.
 * Đầu vào: row, col.
 * Đầu ra: Không.
 * Tác dụng phụ: Highlight ô.
 */
void SDLRenderer::showMove(const int row,
                           const int col,
                           const int player,
                           const bool is_bot,
                           const BotLevel level) {
    std::string symbol = (player == 0) ? "X" : "O";
    char pieceSymbol = (player == 0) ? 'X' : 'O';

    if (row >= 0 && row < boardCachedSize && col >= 0 && col < boardCachedSize) {
        int cell = getCellSize(boardCachedSize);
        int origX = boardOriginX(boardCachedSize);
        int origY = boardOriginY(boardCachedSize);
        int piecePad = std::max(3, static_cast<int>(cell * SYMBOL_PADDING));
        int baseSize = cell - 2 * piecePad;
        int centerX = origX + col * cell + cell / 2;
        int centerY = origY + row * cell + cell / 2;

        SDLAudio::playCharacterMove(player);
        boardCache[row][col] = '-';
        constexpr int FRAMES = 24;
        for (int frame = 0; frame < FRAMES; ++frame) {
            float t = static_cast<float>(frame) / static_cast<float>(FRAMES - 1);
            float eased = 1.0f - (1.0f - t) * (1.0f - t);
            float scale = 2.0f - eased;
            float characterScale = 1.5f - 0.5f * eased;
            int shakeAmplitude = static_cast<int>((1.0f - eased) * 10.0f);
            int shakeX = (frame % 2 == 0) ? -shakeAmplitude : shakeAmplitude;
            int animSize = static_cast<int>(static_cast<float>(baseSize) * scale);
            SDL_Rect animBounds = {
                centerX - animSize / 2,
                centerY - animSize / 2,
                animSize,
                animSize
            };

            drawBoardFrame(boardCache,
                           boardCachedSize,
                           player,
                           360.0 * (1.0 - static_cast<double>(eased)),
                           characterScale,
                           shakeX,
                           0);
            drawPiece(pieceSymbol, animBounds, 255, 360.0 * (1.0 - static_cast<double>(eased)));
            drawActorStatusPanel(player,
                                 is_bot,
                                 " đến lượt...",
                                 {255, 255, 255, 255});
            renderPresent();
            SDL_Delay(16);
        }

        boardCache[row][col] = pieceSymbol;
        hasMoveBanner = true;
        bannerRow = row;
        bannerCol = col;
        bannerPlayer = player;
        bannerIsBot = is_bot;
        drawBoardFrame(boardCache, boardCachedSize);
        drawActorStatusPanel(player,
                             is_bot,
                             " đến lượt...",
                             {255, 255, 255, 255});
        renderPresent();
    }

    if (is_bot) {
        printStatus(std::format("[Move] Bot {} ({}) (Difficulty: {}) -> Row: {}  Col: {}",
                                player + 1,
                                symbol,
                                botToString(static_cast<int>(level)),
                                row,
                                col));
        return;
    }

    printStatus(std::format("[Move] Player {} ({}) -> Row: {}  Col: {}",
                            player + 1,
                            symbol,
                            row,
                            col));
}


/**
 * Mô tả: Hiển thị thông báo nước đi không hợp lệ.
 * Đầu vào: Không.
 * Đầu ra: Không.
 * Tác dụng phụ: Hiển thị lỗi.
 */
void SDLRenderer::showInvalidMove() {
    
    constexpr int SHAKE_FRAMES = 7;
    const int offsets[SHAKE_FRAMES] = {-12, 12, -9, 9, -5, 5, 0};

    for (int i = 0; i < SHAKE_FRAMES; ++i) {
        int offsetX = offsets[i];
        int offsetY = (i % 2 == 0) ? -2 : 2;
        if (offsetX == 0) offsetY = 0;

        drawBoardFrame(boardCache,
                       boardCachedSize,
                       activeTurnPlayer,
                       turnPieceAngle,
                       currentTurnCharacterScale,
                       0,
                       0,
                       offsetX,
                       offsetY);
        drawStatusPanel("Vị trí không hợp lệ. Vui lòng thử lại.",
                        {255, 60, 60, 255},
                        offsetX,
                        offsetY);
        renderPresent();
        SDL_Delay(45);
    }

    drawBoardFrame(boardCache,
                   boardCachedSize,
                   activeTurnPlayer,
                   turnPieceAngle,
                   currentTurnCharacterScale);
    drawStatusPanel("Vị trí không hợp lệ. Vui lòng thử lại.",
                    {255, 60, 60, 255});
    renderPresent();
    SDL_Delay(650);
}


void SDLRenderer::drawPlayerStatus(const int player, const bool is_bot) {
    currentStatusPlayer = player;
    currentStatusIsBot = is_bot;
    drawActorStatusPanel(player,
                         is_bot,
                         " đến lượt...",
                         {255, 255, 255, 255});
}

/**
 * Mô tả: Hiển thị người chơi hiện tại.
 * Đầu vào: player, is_bot.
 * Đầu ra: Không.
 * Tác dụng phụ: Hiển thị thông tin turn.
 */
void SDLRenderer::showPlayer(const int player, const bool is_bot) {
    drawPlayerStatus(player, is_bot);
    renderPresent();
}

void SDLRenderer::showTurnAnimationFrame(const int player,
                                         const bool is_bot,
                                         const BotLevel level) {
    (void)level;
    if (activeTurnPlayer != player) {
        activeTurnPlayer = player;
        turnGrowProgress = 0.0f;
        turnPieceAngle = 0.0;
    }

    constexpr float MAX_TURN_CHARACTER_SCALE = 1.5f;
    turnGrowProgress = std::min(1.0f, turnGrowProgress + 0.035f);
    float easedGrow = 1.0f - (1.0f - turnGrowProgress) * (1.0f - turnGrowProgress);
    float characterScale = 1.0f + (MAX_TURN_CHARACTER_SCALE - 1.0f) * easedGrow;
    currentTurnCharacterScale = characterScale;

    turnPieceAngle += 8.0;
    if (turnPieceAngle >= 360.0) turnPieceAngle -= 360.0;

    drawBoardFrame(boardCache,
                   boardCachedSize,
                   player,
                   turnPieceAngle,
                   characterScale);
    drawPlayerStatus(player, is_bot);
    renderPresent();
}


/**
 * Mô tả: Hiển thị kết quả game.
 * Đầu vào: winner, is_bot, winLine.
 * Đầu ra: Không.
 * Tác dụng phụ: Hiển thị kết quả và highlight đường thắng.
 */
void SDLRenderer::showResult(const int winner, const bool is_bot, const WinLine* winLine) {
    (void)is_bot;

    SDLAudio::prepareResultAudio();
    if (winner == DRAW_RESULT) {
        SDLAudio::playDraw();
    } else if (winner == 0) {
        SDLAudio::playWinDao();
    } else {
        SDLAudio::playWinPhat();
    }

    const int size = boardCachedSize;
    const int cell = getCellSize(size);
    const int origX = boardOriginX(size);
    const int origY = boardOriginY(size);
    const int boardArea = cell * size;
    const SDL_Rect boardBounds = {origX, origY, boardArea, boardArea};

    auto clamp01 = [](float t) {
        if (t < 0.0f) return 0.0f;
        if (t > 1.0f) return 1.0f;
        return t;
    };
    auto lerp = [](float a, float b, float t) { return a + (b - a) * t; };
    auto easeInOut = [](float t) {
        t = (t < 0.0f) ? 0.0f : (t > 1.0f ? 1.0f : t);
        return (t < 0.5f) ? (2.0f * t * t) : (1.0f - std::pow(-2.0f * t + 2.0f, 2.0f) / 2.0f);
    };
    auto easeOut = [](float t) {
        t = (t < 0.0f) ? 0.0f : (t > 1.0f ? 1.0f : t);
        return 1.0f - (1.0f - t) * (1.0f - t);
    };

    auto drawTextureFitCentered = [&](SDL_Texture* texture,
                                      const SDL_Rect& bounds,
                                      Uint8 alpha,
                                      double angle) {
        if (!texture || bounds.w <= 0 || bounds.h <= 0) return;

        int textureW = 0;
        int textureH = 0;
        if (SDL_QueryTexture(texture, nullptr, nullptr, &textureW, &textureH) != 0 ||
            textureW <= 0 || textureH <= 0) {
            return;
        }

        float scale = std::min(static_cast<float>(bounds.w) / static_cast<float>(textureW),
                               static_cast<float>(bounds.h) / static_cast<float>(textureH));
        SDL_Rect dst;
        dst.w = static_cast<int>(static_cast<float>(textureW) * scale);
        dst.h = static_cast<int>(static_cast<float>(textureH) * scale);
        dst.x = bounds.x + (bounds.w - dst.w) / 2;
        dst.y = bounds.y + (bounds.h - dst.h) / 2;

        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
        SDL_SetTextureAlphaMod(texture, alpha);
        SDL_RenderCopyEx(renderer, texture, nullptr, &dst, angle, nullptr, SDL_FLIP_NONE);
        SDL_SetTextureAlphaMod(texture, 255);
    };

    auto drawPieceCentered = [&](char symbol, const SDL_Rect& bounds, Uint8 alpha, double angle) {
        SDL_Texture* texture = nullptr;
        if (symbol == 'X') texture = daoPieceTexture;
        if (symbol == 'O') texture = phatPieceTexture;
        if (texture) {
            drawTextureFitCentered(texture, bounds, alpha, angle);
            return;
        }
        drawPiece(symbol, bounds, alpha, angle);
    };

    
    const bool prevHasMoveBanner = hasMoveBanner;
    hasMoveBanner = false;

    SDL_Texture* resultTexture = nullptr;
    if (winner == DRAW_RESULT) {
        resultTexture = loadCharacterTexture(renderer, "end/hoa.png");
    } else if (winner == 0) {
        resultTexture = loadCharacterTexture(renderer, "end/dao_win.png");
    } else {
        resultTexture = loadCharacterTexture(renderer, "end/phat_win.png");
    }

    auto drawPrompt = [&]() {
        drawStatusPanel("Nhấn phím bất kỳ để thoát game",
                        {255, 255, 255, 255});
    };

    
    
    
    auto discardInputEvents = [&](bool allowQuit) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                if (allowQuit) throw QuitException();
                continue;
            }
            
        }
    };

    
    discardInputEvents(false);

    constexpr int PIECE_PAD_MIN = 3;
    const int piecePad = std::max(PIECE_PAD_MIN, static_cast<int>(static_cast<float>(cell) * SYMBOL_PADDING));
    const int basePieceSize = cell - 2 * piecePad;
    const SDL_FPoint boardCenter = {
        static_cast<float>(origX + boardArea / 2),
        static_cast<float>(origY + boardArea / 2)
    };

    const Uint32 startTicks = SDL_GetTicks();
    Uint32 nowTicks = startTicks;

    auto renderWinFrame = [&](const char baseBoard[][BOARD_N_MAX],
                              const std::vector<SDL_FPoint>& piecePositions,
                              const std::vector<char>& pieceSymbols,
                              const std::vector<float>& pieceScales,
                              const std::vector<Uint8>& pieceAlphas,
                              double angle,
                              Uint8 fadeAlpha,
                              const SDL_FPoint& mergedPos,
                              float mergedScale,
                              Uint8 mergedAlpha,
                              double mergedAngle,
                              Uint8 iconAlpha,
                              float iconScale,
                              bool showPrompt) {
        drawBoardFrame(baseBoard, size);

        if (fadeAlpha > 0) {
            ::drawRect(renderer, 0, 0, screenW, screenH, {0, 0, 0, fadeAlpha}, true);
        }

        
        for (size_t i = 0; i < piecePositions.size(); ++i) {
            char sym = (i < pieceSymbols.size()) ? pieceSymbols[i] : 'X';
            float scale = (i < pieceScales.size()) ? pieceScales[i] : 1.0f;
            Uint8 a = (i < pieceAlphas.size()) ? pieceAlphas[i] : 255;
            if (a == 0 || scale <= 0.0f) continue;
            int s = static_cast<int>(static_cast<float>(basePieceSize) * scale);
            SDL_Rect b = {
                static_cast<int>(piecePositions[i].x - static_cast<float>(s) / 2.0f),
                static_cast<int>(piecePositions[i].y - static_cast<float>(s) / 2.0f),
                s,
                s
            };
            drawPieceCentered(sym, b, a, angle);
        }

        
        if (mergedAlpha > 0 && mergedScale > 0.0f) {
            int s = static_cast<int>(static_cast<float>(basePieceSize) * mergedScale);
            SDL_Rect b = {
                static_cast<int>(mergedPos.x - static_cast<float>(s) / 2.0f),
                static_cast<int>(mergedPos.y - static_cast<float>(s) / 2.0f),
                s,
                s
            };
            drawPieceCentered((winner == 0) ? 'X' : 'O', b, mergedAlpha, mergedAngle);
        }

        
        if (resultTexture && iconAlpha > 0 && iconScale > 0.0f) {
            int iconSize = static_cast<int>(static_cast<float>(boardArea) * iconScale);
            SDL_Rect iconBounds = {
                static_cast<int>(boardCenter.x) - iconSize / 2,
                static_cast<int>(boardCenter.y) - iconSize / 2,
                iconSize,
                iconSize
            };
            drawTextureFitCentered(resultTexture, iconBounds, iconAlpha, 0.0);
        }

        if (showPrompt) {
            drawPrompt();
        }

        renderPresent();
    };

    if (winner == DRAW_RESULT) {
        
        char baseBoard[BOARD_N_MAX][BOARD_N_MAX] = {};
        for (int r = 0; r < BOARD_N_MAX; ++r) {
            for (int c = 0; c < BOARD_N_MAX; ++c) baseBoard[r][c] = boardCache[r][c];
        }

        std::vector<SDL_FPoint> starts;
        std::vector<char> startSymbols;
        for (int r = 0; r < size; ++r) {
            for (int c = 0; c < size; ++c) {
                char sym = boardCache[r][c];
                if (sym == 'X' || sym == 'O') {
                    baseBoard[r][c] = '-';
                    starts.push_back(SDL_FPoint{
                        static_cast<float>(origX + c * cell + cell / 2),
                        static_cast<float>(origY + r * cell + cell / 2)
                    });
                    startSymbols.push_back(sym);
                }
            }
        }

        constexpr Uint32 JUMP_MS = 1150;
        constexpr Uint32 ICON_MS = 950;
        while (true) {
            discardInputEvents(false);
            nowTicks = SDL_GetTicks();
            Uint32 elapsed = nowTicks - startTicks;
            if (elapsed > JUMP_MS + ICON_MS) break;

            float tJump = clamp01(static_cast<float>(elapsed) / static_cast<float>(JUMP_MS));
            float tIcon = clamp01(static_cast<float>(elapsed > JUMP_MS ? elapsed - JUMP_MS : 0) /
                                  static_cast<float>(ICON_MS));

            std::vector<SDL_FPoint> positions = starts;
            std::vector<float> scales(starts.size(), 1.0f);
            std::vector<Uint8> alphas(starts.size(), 255);

            for (size_t i = 0; i < positions.size(); ++i) {
                
                float upPortion = 0.28f;
                float y = starts[i].y;
                if (tJump < upPortion) {
                    float u = easeOut(tJump / upPortion);
                    y = lerp(starts[i].y, starts[i].y - 0.5f * static_cast<float>(cell), u);
                } else {
                    float d = (tJump - upPortion) / (1.0f - upPortion);
                    float fall = d * d;
                    y = lerp(starts[i].y - 0.5f * static_cast<float>(cell),
                             static_cast<float>(screenH + cell),
                             fall);
                    alphas[i] = static_cast<Uint8>(static_cast<float>(255) * (1.0f - 0.35f * d));
                }
                positions[i].y = y;
            }

            Uint8 iconAlpha = (elapsed > JUMP_MS)
                ? static_cast<Uint8>(static_cast<float>(255) * easeOut(tIcon))
                : 0;
            float iconScale = (elapsed > JUMP_MS) ? (0.2f + 0.9f * easeOut(tIcon)) : 0.0f;

            renderWinFrame(baseBoard,
                           positions,
                           startSymbols,
                           scales,
                           alphas,
                           0.0,
                           0,
                           boardCenter,
                           0.0f,
                           0,
                           0.0,
                           iconAlpha,
                           iconScale,
                           false);

            SDL_Delay(16);
        }

        
        SDL_PumpEvents();
        discardInputEvents(false);
        while (true) {
            SDL_Event e;
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_QUIT) throw QuitException();
                if (e.type == SDL_KEYDOWN && e.key.repeat == 0) {
                    if (resultTexture) SDL_DestroyTexture(resultTexture);
                    hasMoveBanner = prevHasMoveBanner;
                    return;
                }
                if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) {
                    if (resultTexture) SDL_DestroyTexture(resultTexture);
                    hasMoveBanner = prevHasMoveBanner;
                    return;
                }
            }

            
            drawBoardFrame(baseBoard, size);
            ::drawRect(renderer, 0, 0, screenW, screenH, {0, 0, 0, 210}, true);
            if (resultTexture) {
                drawTextureFitCentered(resultTexture, boardBounds, 255, 0.0);
            }
            drawPrompt();
            renderPresent();
            SDL_Delay(16);
        }
    }

    
    std::vector<std::pair<int, int>> winCells;
    if (winLine) winCells = winLine->cells;

    char baseBoard[BOARD_N_MAX][BOARD_N_MAX] = {};
    for (int r = 0; r < BOARD_N_MAX; ++r) {
        for (int c = 0; c < BOARD_N_MAX; ++c) baseBoard[r][c] = boardCache[r][c];
    }

    const char winSymbol = (winner == 0) ? 'X' : 'O';

    std::vector<SDL_FPoint> starts;
    starts.reserve(winCells.size());
    std::vector<char> winSymbols;
    winSymbols.reserve(winCells.size());
    for (auto [r, c] : winCells) {
        if (r < 0 || r >= size || c < 0 || c >= size) continue;
        baseBoard[r][c] = '-';
        starts.push_back(SDL_FPoint{
            static_cast<float>(origX + c * cell + cell / 2),
            static_cast<float>(origY + r * cell + cell / 2)
        });
        winSymbols.push_back(winSymbol);
    }

    SDL_FPoint mergePoint = boardCenter;
    if (!starts.empty()) {
        float sx = 0.0f;
        float sy = 0.0f;
        for (auto p : starts) { sx += p.x; sy += p.y; }
        mergePoint = {sx / static_cast<float>(starts.size()),
                      sy / static_cast<float>(starts.size())};
    }

    constexpr Uint32 SPIN_MS = 900;
    constexpr Uint32 MERGE_MS = 900;
    constexpr Uint32 COLLAPSE_MS = 380;
    constexpr Uint32 MOVE_MS = 1000;
    constexpr Uint32 ICON_MS = 1050;

    const Uint32 totalAnim = SPIN_MS + MERGE_MS + COLLAPSE_MS + MOVE_MS + ICON_MS;
    while (true) {
        discardInputEvents(false);
        nowTicks = SDL_GetTicks();
        Uint32 elapsed = nowTicks - startTicks;
        if (elapsed > totalAnim) break;

        double angle = static_cast<double>(elapsed) * 0.75;
        if (angle >= 360.0) angle = std::fmod(angle, 360.0);

        std::vector<SDL_FPoint> positions = starts;
        std::vector<float> scales(starts.size(), 1.0f);
        std::vector<Uint8> alphas(starts.size(), 255);

        SDL_FPoint mergedPos = mergePoint;
        float mergedScale = 0.0f;
        Uint8 mergedAlpha = 0;
        double mergedAngle = angle;
        Uint8 fadeAlpha = 0;
        Uint8 iconAlpha = 0;
        float iconScale = 0.0f;

        const float finalMergedScale =
            static_cast<float>(boardArea) / static_cast<float>(basePieceSize) * 1.5f;

        if (elapsed <= SPIN_MS) {
            
        } else if (elapsed <= SPIN_MS + MERGE_MS) {
            float t = clamp01(static_cast<float>(elapsed - SPIN_MS) / static_cast<float>(MERGE_MS));
            float e = easeInOut(t);
            for (size_t i = 0; i < positions.size(); ++i) {
                positions[i].x = lerp(starts[i].x, mergePoint.x, e);
                positions[i].y = lerp(starts[i].y, mergePoint.y, e);
                
                scales[i] = lerp(1.0f, 1.35f, e);
            }
        } else if (elapsed <= SPIN_MS + MERGE_MS + COLLAPSE_MS) {
            float t = clamp01(static_cast<float>(elapsed - SPIN_MS - MERGE_MS) /
                              static_cast<float>(COLLAPSE_MS));
            Uint8 fadeOut = static_cast<Uint8>(static_cast<float>(255) * (1.0f - t));
            for (size_t i = 0; i < positions.size(); ++i) {
                positions[i] = mergePoint;
                alphas[i] = fadeOut;
                scales[i] = 1.35f;
            }
            mergedPos = mergePoint;
            mergedScale = lerp(1.0f, 1.35f, t);
            mergedAlpha = static_cast<Uint8>(static_cast<float>(255) * t);
        } else if (elapsed <= SPIN_MS + MERGE_MS + COLLAPSE_MS + MOVE_MS) {
            float t = clamp01(static_cast<float>(elapsed - SPIN_MS - MERGE_MS - COLLAPSE_MS) /
                              static_cast<float>(MOVE_MS));
            float e = easeInOut(t);

            
            for (size_t i = 0; i < alphas.size(); ++i) alphas[i] = 0;

            mergedPos.x = lerp(mergePoint.x, boardCenter.x, e);
            mergedPos.y = lerp(mergePoint.y, boardCenter.y, e);
            mergedScale = lerp(1.35f, finalMergedScale, e);
            mergedAlpha = 255;
            fadeAlpha = static_cast<Uint8>(static_cast<float>(220) * easeOut(t));
        } else {
            float t = clamp01(static_cast<float>(elapsed - SPIN_MS - MERGE_MS - COLLAPSE_MS - MOVE_MS) /
                              static_cast<float>(ICON_MS));
            float e = easeOut(t);

            for (size_t i = 0; i < alphas.size(); ++i) alphas[i] = 0;

            mergedPos = boardCenter;
            mergedScale = finalMergedScale;
            mergedAlpha = 255;
            fadeAlpha = 220;
            iconAlpha = static_cast<Uint8>(static_cast<float>(255) * e);
            iconScale = 0.18f + 0.95f * e;
        }

        
        renderWinFrame(baseBoard,
                       positions,
                       winSymbols,
                       scales,
                       alphas,
                       angle,
                       fadeAlpha,
                       mergedPos,
                       mergedScale,
                       mergedAlpha,
                       mergedAngle,
                       iconAlpha,
                       iconScale,
                       false);
        SDL_Delay(16);
    }

    
    SDL_PumpEvents();
    discardInputEvents(false);
    double idleAngle = 0.0;
    while (true) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) throw QuitException();
            if (e.type == SDL_KEYDOWN && e.key.repeat == 0) {
                if (resultTexture) SDL_DestroyTexture(resultTexture);
                hasMoveBanner = prevHasMoveBanner;
                return;
            }
            if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) {
                if (resultTexture) SDL_DestroyTexture(resultTexture);
                hasMoveBanner = prevHasMoveBanner;
                return;
            }
        }

        idleAngle += 2.2;
        if (idleAngle >= 360.0) idleAngle -= 360.0;

        
        const int hugeSize = static_cast<int>(static_cast<float>(boardArea) * 1.5f);
        SDL_Rect hugeBounds = {
            origX + (boardArea - hugeSize) / 2,
            origY + (boardArea - hugeSize) / 2,
            hugeSize,
            hugeSize
        };
        drawBoardFrame(boardCache, size);
        ::drawRect(renderer, 0, 0, screenW, screenH, {0, 0, 0, 220}, true);
        drawPieceCentered(winSymbol, hugeBounds, 220, idleAngle);
        if (resultTexture) {
            drawTextureFitCentered(resultTexture, boardBounds, 255, 0.0);
        }
        drawPrompt();
        renderPresent();
        SDL_Delay(16);
    }
}


/**
 * Mô tả: In kết quả ra stdout (judge mode).
 * Đầu vào: gameResult.
 * Đầu ra: Không.
 * Tác dụng phụ: In console.
 */
void SDLRenderer::printResult(const GameResult& gameResult) {
    
    std::cout << gameResult.winner << " " << gameResult.turns << "\n";
}


/**
 * Mô tả: Giải phóng tài nguyên SDL.
 * Đầu vào: Không.
 * Đầu ra: Không.
 * Tác dụng phụ:
 *   - Destroy renderer và window.
 *   - Shutdown SDL subsystem.
 */
void SDLRenderer::close() {
    
    
    
    
    logRenderStats(true);

    SDLAudio::close();

    if (font)         { TTF_CloseFont(font);         font         = nullptr; }
    if (fontLarge)    { TTF_CloseFont(fontLarge);    fontLarge    = nullptr; }
    if (titleFont)    { TTF_CloseFont(titleFont);    titleFont    = nullptr; }
    if (subtitleFont) { TTF_CloseFont(subtitleFont); subtitleFont = nullptr; }
    if (backgroundTexture) {
        SDL_DestroyTexture(backgroundTexture);
        backgroundTexture = nullptr;
    }
    if (menuBackgroundTexture) {
        SDL_DestroyTexture(menuBackgroundTexture);
        menuBackgroundTexture = nullptr;
    }
    if (boardBackgroundTexture) {
        SDL_DestroyTexture(boardBackgroundTexture);
        boardBackgroundTexture = nullptr;
    }
    if (miniBoardBackgroundTexture) {
        SDL_DestroyTexture(miniBoardBackgroundTexture);
        miniBoardBackgroundTexture = nullptr;
    }
    if (titleCornerTexture) {
        SDL_DestroyTexture(titleCornerTexture);
        titleCornerTexture = nullptr;
    }
    if (daoCharacterTexture) {
        SDL_DestroyTexture(daoCharacterTexture);
        daoCharacterTexture = nullptr;
    }
    if (phatCharacterTexture) {
        SDL_DestroyTexture(phatCharacterTexture);
        phatCharacterTexture = nullptr;
    }
    if (daoPieceTexture) {
        SDL_DestroyTexture(daoPieceTexture);
        daoPieceTexture = nullptr;
    }
    if (phatPieceTexture) {
        SDL_DestroyTexture(phatPieceTexture);
        phatPieceTexture = nullptr;
    }
 
    if (renderer) { SDL_DestroyRenderer(renderer); renderer = nullptr; }
    if (window)   { SDL_DestroyWindow(window);     window   = nullptr; }
 
    TTF_Quit();
    IMG_Quit();
    SDL_Quit();
}
