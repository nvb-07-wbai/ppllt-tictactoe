/**
 * SDL Renderer header file
 *
 */
#pragma once



/* ---------- Importing ---------- */
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

#include "../game/interface/i_renderer.h"
#include "../game/logic.h"




/* ---------- Declarations ---------- */
/**
 * Mô tả: Lớp Renderer sử dụng SDL để hiển thị giao diện đồ họa (GUI).
 * Đầu vào: Không (khởi tạo thông qua init với RunConfig).
 * Đầu ra: Không.
 * Tác dụng phụ:
 *   - Tạo cửa sổ SDL và context render.
 *   - Vẽ các thành phần giao diện (board, text, UI).
 * NOTE: Phải gọi init() trước khi sử dụng các hàm render.
 */
class SDLRenderer : public I_Renderer {
   private:
    SDL_Window* window = nullptr;            // Con trỏ tới cửa sổ SDL
    SDL_Renderer* renderer = nullptr;    // Context để vẽ (rendering)

    SDL_Texture* backgroundTexture = nullptr;
    SDL_Texture* menuBackgroundTexture = nullptr;
    SDL_Texture* boardBackgroundTexture = nullptr;
    SDL_Texture* miniBoardBackgroundTexture = nullptr;
    SDL_Texture* titleCornerTexture = nullptr;
    SDL_Texture* daoCharacterTexture = nullptr;
    SDL_Texture* phatCharacterTexture = nullptr;
    SDL_Texture* daoPieceTexture = nullptr;
    SDL_Texture* phatPieceTexture = nullptr;

    TTF_Font* font      = nullptr;
    TTF_Font* fontLarge = nullptr;
    TTF_Font* titleFont = nullptr;
    TTF_Font* subtitleFont = nullptr;

    int screenW = 800;
    int screenH = 800;
    int padding = 60;
    mutable int boardCachedSize = 3;
    char boardCache[BOARD_N_MAX][BOARD_N_MAX] = {};
    int activeTurnPlayer = NO_CONTEXT;
    int currentStatusPlayer = NO_CONTEXT;
    bool currentStatusIsBot = false;
    bool hasMoveBanner = false;
    int bannerRow = 0;
    int bannerCol = 0;
    int bannerPlayer = NO_CONTEXT;
    bool bannerIsBot = false;
    double turnPieceAngle = 0.0;
    float turnGrowProgress = 0.0f;
    float currentTurnCharacterScale = 1.0f;
    int audioMasterVolume = 100;
    int audioCharacterVolume = 100;
    int audioGameVolume = 100;
    int audioMusicVolume = 100;
    bool inBoardScene = false;
    Uint64 renderFrameStartCounter = 0;
    Uint64 renderLastPresentCounter = 0;
    Uint64 renderStatsStartCounter = 0;
    Uint64 renderWindowStartCounter = 0;
    unsigned long long renderFrameCount = 0;
    unsigned long long renderWindowFrameCount = 0;
    double renderTotalFrameSeconds = 0.0;
    double renderWindowFrameSeconds = 0.0;
    double renderMaxFrameSeconds = 0.0;
    double renderWindowMaxFrameSeconds = 0.0;
    bool renderFrameActive = false;
    static constexpr unsigned long long RENDER_STATS_LOG_INTERVAL_FRAMES = 120;

    void beginRenderFrame();

    void recordRenderedFrame(Uint64 frameStartCounter, Uint64 frameEndCounter);

    void logRenderStats(bool finalReport);

    
/**
     * Mô tả: Đẩy nội dung đã vẽ lên màn hình (swap buffer).
     * Đầu vào: Không.
     * Đầu ra: Không.
     * Tác dụng phụ: Hiển thị frame hiện tại lên cửa sổ.
     * NOTE: Phải gọi sau khi hoàn tất các lệnh vẽ.
     */
    void renderPresent();

    
/**
     * Mô tả: Vẽ hình chữ nhật lên màn hình.
     * Đầu vào:
     *   - x, y: tọa độ góc trên bên trái.
     *   - w, h: chiều rộng và chiều cao.
     *   - color: màu sắc (SDL_Color).
     *   - filled: true nếu vẽ hình đặc, false nếu chỉ vẽ viền.
     * Đầu ra: Không.
     * Tác dụng phụ: Vẽ trực tiếp lên renderer.
     */
    void drawRect(int x, int y, int w, int h, SDL_Color color, bool filled);

    void drawText(const std::string& text, int x, int y,
                  SDL_Color color, bool large = false);

    void drawTextCentered(const std::string& text, int centerX, int y,
                          SDL_Color color, TTF_Font* customFont = nullptr);

    void drawTextOutlinedCentered(const std::string& text, int centerX, int y,
                                  SDL_Color fill, SDL_Color outline,
                                  TTF_Font* customFont = nullptr);

    int measureTextWidth(const std::string& text, TTF_Font* customFont = nullptr) const;

    int measureTextHeight(TTF_Font* customFont = nullptr) const;

    void drawBackground();

    void drawMenuButton(const std::string& label, int x, int y, int w, int h);

    void drawOkButton(int x, int y, int w, int h);

    void drawTextureFit(SDL_Texture* texture,
                        const SDL_Rect& bounds,
                        Uint8 alpha = 255,
                        double angle = 0.0);

    void drawPiece(char symbol,
                   const SDL_Rect& bounds,
                   Uint8 alpha = 255,
                   double angle = 0.0);

    void drawBoardCharacters(int boardX,
                             int boardY,
                             int boardArea,
                             int activePlayer = NO_CONTEXT,
                             double activePieceAngle = 0.0,
                             float activeCharacterScale = 1.0f,
                             int shakeX = 0,
                             int shakeY = 0);

    void drawBoardFrame(const char board[][BOARD_N_MAX],
                        const int size,
                        int activePlayer = NO_CONTEXT,
                        double activePieceAngle = 0.0,
                        float activeCharacterScale = 1.0f,
                        int shakeX = 0,
                        int shakeY = 0,
                        int frameOffsetX = 0,
                        int frameOffsetY = 0);

    void drawPlayerStatus(const int player, const bool is_bot);

    void drawStatusPanel(const std::string& message,
                         SDL_Color textColor,
                         int offsetX = 0,
                         int offsetY = 0);

    void drawActorLine(int centerX,
                       int y,
                       int maxWidth,
                       const int player,
                       const bool is_bot,
                       const std::string& suffix,
                       SDL_Color textColor);

    void drawActorStatusPanel(const int player,
                              const bool is_bot,
                              const std::string& suffix,
                              SDL_Color textColor,
                              int offsetX = 0,
                              int offsetY = 0);

    void drawMoveBanner(const int row,
                        const int col,
                        const int player,
                        const bool is_bot,
                        int offsetX = 0,
                        int offsetY = 0);

    void applyAudioSettingsContext(int context);

    void drawMiniBoardPreview(int boardSize, int goal, int x, int y, int area);

    void drawNumberSetupMenu(const std::string& title,
                             int value,
                             int minValue,
                             int maxValue,
                             int boardSize,
                             bool showGoal);

    void drawBotLevelMenu(const std::string& title, int selectedLevel);
                  
    int getCellSize(int size) const;

    int boardOriginX(int size) const;

    int boardOriginY(int size) const;

   public:
    
/**
     * Mô tả: Constructor khởi tạo SDLRenderer.
     * Đầu vào: Không.
     * Đầu ra: Không.
     * Tác dụng phụ: Khởi tạo các con trỏ về nullptr.
     */
    SDLRenderer();

    
/**
     * Mô tả: Destructor giải phóng tài nguyên SDL.
     * Đầu vào: Không.
     * Đầu ra: Không.
     * Tác dụng phụ: Giải phóng window và renderer nếu đã tạo.
     */
    ~SDLRenderer();

    
/**
     * Mô tả: Khởi tạo hệ thống SDL (window, renderer, font, ...).
     * Đầu vào: config - cấu hình runtime (kích thước màn hình, layout,...).
     * Đầu ra: Không.
     * Tác dụng phụ:
     *   - Tạo window SDL.
     *   - Tạo renderer.
     * NOTE: Bắt buộc gọi trước khi render bất kỳ thứ gì.
     */
    void init(const RunConfig& config) override;

    
/**
     * Mô tả: Xóa màn hình (clear toàn bộ frame hiện tại).
     * Đầu vào: Không.
     * Đầu ra: Không.
     * Tác dụng phụ: Reset nội dung render.
     */
    void clearScreen() override;

    
/**
     * Mô tả: Hiển thị menu lựa chọn (UI).
     * Đầu vào:
     *   - selectType: loại menu cần hiển thị.
     *   - context: thông tin bổ sung (ví dụ index bot).
     * Đầu ra: Không.
     * Tác dụng phụ: Vẽ nội dung UI lên màn hình.
     */
    void showSelectMenu(SelectType selectType, int context = NO_CONTEXT) override;

    
/**
     * Mô tả: Hiển thị thông báo lựa chọn không hợp lệ.
     * Đầu vào:
     *   - selectType: loại input.
     *   - context: giá trị input sai.
     * Đầu ra: Không.
     * Tác dụng phụ: Hiển thị thông báo lỗi trên UI.
     */
    void showInvalidSelect(SelectType selectType, int context = NO_CONTEXT) override;

    
/**
     * Mô tả: Hiển thị thông báo lựa chọn hợp lệ.
     * Đầu vào:
     *   - selectType: loại input.
     *   - context: giá trị đã chọn.
     * Đầu ra: Không.
     * Tác dụng phụ: Hiển thị thông báo xác nhận trên UI.
     */
    void showValidSelect(SelectType selectType, int context = NO_CONTEXT) override;

    
/**
     * Mô tả: Hiển thị bàn cờ lên màn hình.
     * Đầu vào:
     *   - board: ma trận trạng thái bàn cờ.
     *   - size: kích thước bàn cờ.
     * Đầu ra: Không.
     * Tác dụng phụ: Vẽ grid và ký hiệu X/O.
     */
    void displayBoard(const char board[][BOARD_N_MAX], const int size) override;

    
/**
     * Mô tả: Hiển thị nước đi vừa thực hiện.
     * Đầu vào:
     *   - row, col: tọa độ nước đi.
     * Đầu ra: Không.
     * Tác dụng phụ: Có thể highlight ô vừa chọn.
     */
    void showMove(const int row,
                  const int col,
                  const int player = NO_CONTEXT,
                  const bool is_bot = false,
                  const BotLevel level = BotLevel::INVALID_LV) override;

    
/**
     * Mô tả: Hiển thị thông báo nước đi không hợp lệ.
     * Đầu vào: Không.
     * Đầu ra: Không.
     * Tác dụng phụ: Hiển thị lỗi trên UI.
     */
    void showInvalidMove() override;

    
/**
     * Mô tả: Hiển thị thông tin người chơi hiện tại.
     * Đầu vào:
     *   - player: index người chơi (0 hoặc 1).
     *   - is_bot: true nếu là bot.
     * Đầu ra: Không.
     * Tác dụng phụ: Hiển thị trạng thái turn.
     */
    void showPlayer(const int player, const bool is_bot) override;

    void showTurnAnimationFrame(const int player,
                                const bool is_bot,
                                const BotLevel level = BotLevel::INVALID_LV) override;

    
/**
     * Mô tả: Hiển thị kết quả trận đấu.
     * Đầu vào:
     *   - winner: người thắng (-1 nếu hòa).
     *   - is_bot: người thắng có phải bot không.
     *   - winLine: danh sách ô thắng (nếu có).
     * Đầu ra: Không.
     * Tác dụng phụ: Hiển thị kết quả và highlight đường thắng.
     */
    void showResult(const int winner, const bool is_bot, const WinLine* winLine = nullptr) override;

    
/**
     * Mô tả: In kết quả ra stdout (dùng cho judge mode).
     * Đầu vào: gameResult - kết quả game.
     * Đầu ra: Không.
     * Tác dụng phụ: In ra console.
     */
    void printResult(const GameResult& gameResult) override;

    
/**
     * Mô tả: Giải phóng tài nguyên SDL.
     * Đầu vào: Không.
     * Đầu ra: Không.
     * Tác dụng phụ:
     *   - Destroy renderer và window.
     *   - Shutdown SDL subsystem.
     */
    void close() override;
};
