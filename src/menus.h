#ifndef MENUS_H
#define MENUS_H

#include <stdbool.h>
#include <stdint.h>

/**
 * menus.h - All that isn't the game itself. Each returns when it's over; QUIT on the title or in the pause leaves the program.
 */

// Waits for the next frame, and reads the buttons
void next_frame(void);

// True: nobody did anything for a minute, so show the demo
bool show_title(void);

typedef enum { PAUSE_RESUME, PAUSE_END_GAME } PauseAnswer;
PauseAnswer show_pause(void);

void show_level_up(void);

// How it went, and the initials if it was a good one
void show_results(void);

// Over the game, which goes on
void show_crash(void);
void show_demo_message(void);

#endif // MENUS_H
