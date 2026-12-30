/*
 * highscore.c - High score system implementation for RPMegaFighter
 */

#include "highscore.h"
#include <fcntl.h>
#include <string.h>
#include <unistd.h>

HighScore high_scores[MAX_HIGH_SCORES];

static void init_high_scores(void)
{
    for (uint8_t i = 0; i < MAX_HIGH_SCORES; i++) {
        strcpy(high_scores[i].name, "AAA");
        high_scores[i].score = (MAX_HIGH_SCORES - i) * 10;  // 100, 90, 80, ...
    }
}

void load_high_scores(void)
{
    int fd = open(HIGH_SCORE_FILE, O_RDONLY);
    int size = 0;
    if (fd >= 0) {
        size = read(fd, high_scores, sizeof(high_scores));
        close(fd);
    }
    if (size != sizeof(high_scores)) init_high_scores();
    for (uint8_t i = 0; i < MAX_HIGH_SCORES; i++) high_scores[i].name[HIGH_SCORE_NAME_LEN] = 0;
}

static void save_high_scores(void)
{
    int fd = open(HIGH_SCORE_FILE, O_WRONLY | O_CREAT | O_TRUNC);
    if (fd < 0) return;
    write(fd, high_scores, sizeof(high_scores));
    close(fd);
}

int8_t check_high_score(int16_t score)
{
    for (uint8_t i = 0; i < MAX_HIGH_SCORES; i++) {
        if (score > high_scores[i].score) return i;
    }
    return -1;
}

void insert_high_score(int8_t position, const char *name, int16_t score)
{
    if (position < 0 || position >= MAX_HIGH_SCORES) return;
    for (int8_t i = MAX_HIGH_SCORES - 1; i > position; i--) high_scores[i] = high_scores[i - 1];
    strcpy(high_scores[position].name, name);
    high_scores[position].score = score;
    save_high_scores();
}
