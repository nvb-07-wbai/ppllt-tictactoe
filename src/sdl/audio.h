#pragma once

namespace SDLAudio {

void init();
void close();

void setVolumes(int masterVolume,
                int characterVolume,
                int gameVolume,
                int musicVolume);

void playClick();
void playWinDao();
void playWinPhat();
void playDraw();
void playCharacterMove(int player);
void playStart();
void playMenuMusic();
void playBoardMusic();
void playMusic();
void prepareResultAudio();

}
