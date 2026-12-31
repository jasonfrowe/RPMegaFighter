#include "input.h"
#include "constants.h"
#include "usb_hid_keys.h"
#include <rp6502.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

gamepad_t gamepad[GAMEPAD_COUNT];

// Keyboard state (defined in definitions.h, but declared here)
uint8_t keystates[KEYBOARD_BYTES] = {0};
bool handled_key = false;

// Button mapping storage
ButtonMapping button_mappings[GAMEPAD_COUNT][ACTION_COUNT];

#define ANALOG_DEADZONE 32

uint8_t pressed;
static uint8_t held;
static uint8_t repeat_timer;
static bool swallowing = false;

#define PRESS_DIRECTIONS (PRESS_UP | PRESS_DOWN | PRESS_LEFT | PRESS_RIGHT)
#define REPEAT_DELAY 24 // frames, until the first
#define REPEAT_EVERY 6

static bool is_default_move_input_pressed(uint8_t player_id, GameAction action)
{
    const gamepad_t *pad = &gamepad[player_id];

    switch (action) {
        case ACTION_THRUST:
            return ((pad->dpad & GP_DPAD_UP) != 0) ||
                   ((pad->sticks & GP_LSTICK_UP) != 0) ||
                   (pad->ly <= -ANALOG_DEADZONE);
        case ACTION_REVERSE_THRUST:
            return ((pad->dpad & GP_DPAD_DOWN) != 0) ||
                   ((pad->sticks & GP_LSTICK_DOWN) != 0) ||
                   (pad->ly >= ANALOG_DEADZONE);
        case ACTION_ROTATE_LEFT:
            return ((pad->dpad & GP_DPAD_LEFT) != 0) ||
                   ((pad->sticks & GP_LSTICK_LEFT) != 0) ||
                   (pad->lx <= -ANALOG_DEADZONE);
        case ACTION_ROTATE_RIGHT:
            return ((pad->dpad & GP_DPAD_RIGHT) != 0) ||
                   ((pad->sticks & GP_LSTICK_RIGHT) != 0) ||
                   (pad->lx >= ANALOG_DEADZONE);
        default:
            return false;
    }
}

static bool is_action_down(uint8_t player_id, GameAction action);

void swallow_buttons(void)
{
    swallowing = true;
    pressed = 0;
}

static void update_pressed(void)
{
    uint8_t now = 0;
    if (is_action_down(0, ACTION_THRUST)) now |= PRESS_UP;
    if (is_action_down(0, ACTION_REVERSE_THRUST)) now |= PRESS_DOWN;
    if (is_action_down(0, ACTION_ROTATE_LEFT)) now |= PRESS_LEFT;
    if (is_action_down(0, ACTION_ROTATE_RIGHT)) now |= PRESS_RIGHT;
    if (is_action_down(0, ACTION_FIRE)) now |= PRESS_FIRE;
    if (key(KEY_BACKSPACE)) now |= PRESS_BACK;
    if (is_action_down(0, ACTION_PAUSE) || key(KEY_P)) now |= PRESS_PAUSE;
    if (key(KEY_ENTER)) now |= PRESS_FIRE; // it pauses a game, but on a menu it chooses
    if (key(KEY_ESC)) now |= PRESS_ESC;
    if (gamepad[0].dpad & GP_CONNECTED) {
        if (gamepad[0].btn0 & GP_BTN_B) now |= PRESS_BACK;
    }

    if (swallowing) {
        if (now & ~PRESS_DIRECTIONS) now &= PRESS_DIRECTIONS;
        else swallowing = false;
    }

    pressed = now & ~held;
    if (pressed || !(now & PRESS_DIRECTIONS)) {
        repeat_timer = REPEAT_DELAY;
    } else if (--repeat_timer == 0) {
        repeat_timer = REPEAT_EVERY;
        pressed = now & PRESS_DIRECTIONS;
    }
    held = now;
}

/**
 * Read keyboard and gamepad input
 */
void handle_input(void)
{
    // Read all keyboard state bytes
    RIA.addr0 = KEYBOARD_INPUT;
    RIA.step0 = 1;
    for (uint8_t i = 0; i < KEYBOARD_BYTES; i++) {
        keystates[i] = RIA.rw0;
    }
    
    // Read gamepad data
    RIA.addr0 = GAMEPAD_INPUT;
    RIA.step0 = 1;
    for (uint8_t i = 0; i < GAMEPAD_COUNT; i++) {
        gamepad[i].dpad = RIA.rw0;
        gamepad[i].sticks = RIA.rw0;
        gamepad[i].btn0 = RIA.rw0;
        gamepad[i].btn1 = RIA.rw0;
        gamepad[i].lx = RIA.rw0;
        gamepad[i].ly = RIA.rw0;
        gamepad[i].rx = RIA.rw0;
        gamepad[i].ry = RIA.rw0;
        gamepad[i].l2 = RIA.rw0;
        gamepad[i].r2 = RIA.rw0;
    }

    update_pressed();
}

/**
 * Initialize input system with default button mappings
 */
void init_input_system(void)
{
    for (uint8_t player = 0; player < GAMEPAD_COUNT; player++) reset_button_mappings(player);
}

/**
 * Reset to default button mappings for a specific player
 */
void reset_button_mappings(uint8_t player_id)
{
    if (player_id >= GAMEPAD_COUNT) return;
    
    // ACTION_THRUST: Up Arrow or Left Stick Up
    button_mappings[player_id][ACTION_THRUST].keyboard_key = KEY_UP;
    button_mappings[player_id][ACTION_THRUST].gamepad_button = GP_FIELD_STICKS; // sticks field
    button_mappings[player_id][ACTION_THRUST].gamepad_mask = GP_LSTICK_UP;
    
    // ACTION_REVERSE_THRUST: Down Arrow or Left Stick Down
    button_mappings[player_id][ACTION_REVERSE_THRUST].keyboard_key = KEY_DOWN;
    button_mappings[player_id][ACTION_REVERSE_THRUST].gamepad_button = GP_FIELD_STICKS; // sticks field
    button_mappings[player_id][ACTION_REVERSE_THRUST].gamepad_mask = GP_LSTICK_DOWN;
    
    // ACTION_ROTATE_LEFT: Left Arrow or Left Stick Left
    button_mappings[player_id][ACTION_ROTATE_LEFT].keyboard_key = KEY_LEFT;
    button_mappings[player_id][ACTION_ROTATE_LEFT].gamepad_button = GP_FIELD_STICKS; // sticks field
    button_mappings[player_id][ACTION_ROTATE_LEFT].gamepad_mask = GP_LSTICK_LEFT;
    
    // ACTION_ROTATE_RIGHT: Right Arrow or Left Stick Right
    button_mappings[player_id][ACTION_ROTATE_RIGHT].keyboard_key = KEY_RIGHT;
    button_mappings[player_id][ACTION_ROTATE_RIGHT].gamepad_button = GP_FIELD_STICKS; // sticks field
    button_mappings[player_id][ACTION_ROTATE_RIGHT].gamepad_mask = GP_LSTICK_RIGHT;
    
    // ACTION_FIRE: Space or A button
    button_mappings[player_id][ACTION_FIRE].keyboard_key = KEY_SPACE;
    button_mappings[player_id][ACTION_FIRE].gamepad_button = GP_FIELD_BTN0; // btn0 field
    button_mappings[player_id][ACTION_FIRE].gamepad_mask = GP_BTN_A;
    
    // ACTION_SUPER_FIRE: C key or B button (for sbullets)
    button_mappings[player_id][ACTION_SUPER_FIRE].keyboard_key = KEY_C;
    button_mappings[player_id][ACTION_SUPER_FIRE].gamepad_button = GP_FIELD_BTN0; // btn0 field
    button_mappings[player_id][ACTION_SUPER_FIRE].gamepad_mask = GP_BTN_X;
    
    // ACTION_PAUSE: START button
    button_mappings[player_id][ACTION_PAUSE].keyboard_key = KEY_ENTER;
    button_mappings[player_id][ACTION_PAUSE].gamepad_button = GP_FIELD_BTN1; // btn1 field
    button_mappings[player_id][ACTION_PAUSE].gamepad_mask = GP_BTN_START;
}

/**
 * Check if a game action is active for a specific player
 */
bool is_action_pressed(uint8_t player_id, GameAction action)
{
    if (swallowing && action >= ACTION_FIRE) return false;
    return is_action_down(player_id, action);
}

static bool is_action_down(uint8_t player_id, GameAction action)
{
    if (player_id >= GAMEPAD_COUNT || action >= ACTION_COUNT) {
        return false;
    }
    
    ButtonMapping* mapping = &button_mappings[player_id][action];
    
    // Check keyboard (player 0 only for now)
    if (player_id == 0) {
        if (key(mapping->keyboard_key)) {
            return true;
        }
    }
    
    // Only check gamepad if one is connected
    if (!(gamepad[player_id].dpad & GP_CONNECTED)) {
        return false;
    }
    
    // Check gamepad
    uint8_t gamepad_value = 0;
    switch (mapping->gamepad_button) {
        case 0: gamepad_value = gamepad[player_id].dpad; break;
        case 1: gamepad_value = gamepad[player_id].sticks; break;
        case 2: gamepad_value = gamepad[player_id].btn0; break;
        case 3: gamepad_value = gamepad[player_id].btn1; break;
    }

    if ((gamepad_value & mapping->gamepad_mask) != 0) {
        return true;
    }

    // Always accept both D-pad and analog-stick movement for core directional actions.
    return is_default_move_input_pressed(player_id, action);
}

/**
 * Set button mapping for a specific action
 */
void set_button_mapping(uint8_t player_id, GameAction action,
                       uint8_t keyboard_key, uint8_t gamepad_button, uint8_t gamepad_mask)
{
    if (player_id >= GAMEPAD_COUNT || action >= ACTION_COUNT) {
        return;
    }
    
    button_mappings[player_id][action].keyboard_key = keyboard_key;
    button_mappings[player_id][action].gamepad_button = gamepad_button;
    button_mappings[player_id][action].gamepad_mask = gamepad_mask;
}

/**
 * Get current button mapping for an action
 */
ButtonMapping get_button_mapping(uint8_t player_id, GameAction action)
{
    ButtonMapping empty = {0, 0, 0};
    
    if (player_id >= GAMEPAD_COUNT || action >= ACTION_COUNT) {
        return empty;
    }
    
    return button_mappings[player_id][action];
}

/**
 * Quick interactive input test: stays running until PAUSE action (START) is pressed.
 * Reports mapped action press/release events for player 0 only.
 */
#ifdef INPUT_TEST
void init_input_system_test(void)
{
    printf("\nInput test mode: press mapped gamepad buttons to see actions.\n");
    printf("Press START (mapped to PAUSE action) to finish the test.\n");

    uint8_t vsync_last_test = RIA.vsync;

    bool action_pressed[ACTION_COUNT];
    for (uint8_t i = 0; i < ACTION_COUNT; i++) action_pressed[i] = false;

    const char *action_names[ACTION_COUNT] = {
        "THRUST",
        "REVERSE_THRUST",
        "ROTATE_LEFT",
        "ROTATE_RIGHT",
        "FIRE",
        "SUPER_FIRE",
        "PAUSE"
    };

    while (true) {
        if (RIA.vsync == vsync_last_test)
            continue;
        vsync_last_test = RIA.vsync;

        // Read gamepad data only
        RIA.addr0 = GAMEPAD_INPUT;
        RIA.step0 = 1;
        for (uint8_t i = 0; i < GAMEPAD_COUNT; i++) {
            gamepad[i].dpad = RIA.rw0;
            gamepad[i].sticks = RIA.rw0;
            gamepad[i].btn0 = RIA.rw0;
            gamepad[i].btn1 = RIA.rw0;
            gamepad[i].lx = RIA.rw0;
            gamepad[i].ly = RIA.rw0;
            gamepad[i].rx = RIA.rw0;
            gamepad[i].ry = RIA.rw0;
            gamepad[i].l2 = RIA.rw0;
            gamepad[i].r2 = RIA.rw0;
        }

        // Check each mapped action for player 0 and report events
        for (uint8_t action = 0; action < ACTION_COUNT; action++) {
            ButtonMapping *m = &button_mappings[0][action];
            uint8_t value = 0;
            switch (m->gamepad_button) {
                case 0: value = gamepad[0].dpad; break;
                case 1: value = gamepad[0].sticks; break;
                case 2: value = gamepad[0].btn0; break;
                case 3: value = gamepad[0].btn1; break;
                default: value = 0; break;
            }

            bool now = (value & m->gamepad_mask) != 0;
            if (now && !action_pressed[action]) {
                action_pressed[action] = true;
                printf("Action %s pressed\n", action_names[action]);
                if (action == ACTION_PAUSE) {
                    printf("PAUSE action pressed — exiting input test.\n");
                    return;
                }
            } else if (!now && action_pressed[action]) {
                action_pressed[action] = false;
                printf("Action %s released\n", action_names[action]);
            }
        }
    }
}
#endif // INPUT_TEST
