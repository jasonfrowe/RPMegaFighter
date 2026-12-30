/*
 * highscore.h - High score system for RPMegaFighter
 */

#ifndef HIGHSCORE_H
#define HIGHSCORE_H

#include <stdint.h>
#include "constants.h"

// As it is in the file
typedef struct {
    char name[HIGH_SCORE_NAME_LEN + 1];  // 3 chars + null terminator
    int16_t score;
} HighScore;

extern HighScore high_scores[MAX_HIGH_SCORES];

// From the file, or the ones to start with if there's none
void load_high_scores(void);

// The place in the list (0-9), or -1 if it isn't good enough
int8_t check_high_score(int16_t score);

// Puts it in the list, and the list in the file
void insert_high_score(int8_t position, const char *name, int16_t score);

#endif // HIGHSCORE_H
