#pragma once
#include <stdint.h>
void startGame(int record);
void tickGame(void);
void tapGame(int x,int y);
void pauseGame(void);
int gameState(void);
int gameBest(void);
const uint32_t *frameGame(void);
