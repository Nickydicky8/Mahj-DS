#ifndef AMERICAN_MAHJONGG_INPUT_H
#define AMERICAN_MAHJONGG_INPUT_H

#include "game.h"

/* Reads the keys and touch screen once per frame and acts on them.
   Returns INPUT_TO_MENU when the player asks for the main menu (B after a
   hand ends), otherwise INPUT_PLAY. */
#define INPUT_PLAY    0
#define INPUT_TO_MENU 1
int input_update(GameState *game);

#endif
