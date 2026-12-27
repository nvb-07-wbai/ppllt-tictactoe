# Media Assets Notice

Third-party and unclear-rights media assets used in the original course build are **intentionally excluded** from this public repository:

- **Background music & win tracks** (`sound_nen_*.wav`, `sound_win_*.wav`): sourced from YouTube videos.
- **Character voice lines** (`sound_nv_dao_*.wav`, `sound_nv_phat_*.wav`): extracted from *Honor of Kings* (Tencent IP).
- **Fonts** (`Tieu_de.ttf`, `Co_ban.otf`): Vietnamese-localized commercial fonts (*Fz Mustang* / *Fz Dom Casual*).
- **Derivative artwork** (`background/`, `end/`, `nv_dao/`, `nv_phat/`): AI-edited images created from third-party references.

The Terminal version (`-DENABLE_SDL=OFF` or running without `-g`) requires **no assets at all**.

## Expected Directory Layout (for SDL2 GUI Mode)

If you supply your own compatible local assets, place them under `assets/` with the following structure:

```text
assets/
├── background/
│   ├── bg_bancomn.png      # Mini-board preview background
│   ├── bg_nen.png          # General background texture
│   ├── g_banco.png         # In-game board background
│   ├── g_nen.png           # Title-screen corner illustration
│   └── menu.png            # Menu screen background
├── end/
│   ├── dao_win.png         # Player 1 (X) victory artwork
│   ├── hoa.png             # Draw result artwork
│   └── phat_win.png        # Player 2 (O) victory artwork
├── font/
│   ├── Co_ban.otf          # Body/UI font (TTF/OTF supported)
│   └── Tieu_de.ttf         # Title/display font (TTF/OTF supported)
├── nv_dao/
│   ├── bg_dao.png          # Player 1 (X) piece icon
│   └── nv_dao.png          # Player 1 (X) character portrait
├── nv_phat/
│   ├── bg_phat.png         # Player 2 (O) piece icon
│   └── nv_phat.png         # Player 2 (O) character portrait
└── sounds/
    ├── sound_click.wav     # UI click SFX
    ├── sound_draw.wav      # Draw result SFX
    ├── sound_nen_1.wav     # Menu background music
    ├── sound_nen_2.wav     # Board background music
    ├── sound_nv_dao_1.wav  # Player 1 move voice (1..4)
    ├── sound_nv_dao_2.wav
    ├── sound_nv_dao_3.wav
    ├── sound_nv_dao_4.wav
    ├── sound_nv_phat_1.wav # Player 2 move voice (1..4)
    ├── sound_nv_phat_2.wav
    ├── sound_nv_phat_3.wav
    ├── sound_nv_phat_4.wav
    ├── sound_start.wav     # Game start SFX
    ├── sound_win_dao.wav   # Player 1 victory music
    └── sound_win_phat.wav  # Player 2 victory music
```

## Notes on Formats & Missing-Asset Fallback

- **Audio fallback:** `SDLAudio` checks `.wav` first and automatically falls back to `.mp3` with the same basename if the `.wav` file is missing. Missing audio files are logged once at `DEBUG` level and silently skipped.
- **Image fallback:** Missing PNG textures return `nullptr`; `SDLRenderer` falls back to solid colors and procedural X/O shapes drawn with SDL primitives.
- **Font fallback:** On Windows, `SDLRenderer` falls back to system fonts under `C:/Windows/Fonts/` (`tahoma.ttf`, `arial.ttf`, `times.ttf`) when `assets/font/` files are absent.
- **CMake copying:** `CMakeLists.txt` copies `assets/` beside the built executable only when `ENABLE_SDL=ON` and `assets/background/` exists.
