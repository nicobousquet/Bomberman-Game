#include "../sources/include/input.h"
#include "test_framework.h"
#include <SDL/SDL.h>
#include <stdlib.h>
#include <string.h>

static SDL_keysym keysym(SDLKey key, SDLMod mod) {
    SDL_keysym result;

    memset(&result, 0, sizeof(result));
    result.sym = key;
    result.mod = mod;

    return result;
}

/* 1 if the key is mapped to `expected`. */
static int maps_to(SDLKey key, SDLMod mod, enum game_command expected) {
    enum game_command command;

    return input_command_of_key(keysym(key, mod), &command) && command == expected;
}

static void test_keys_are_mapped_to_commands(void) {
    CHECK(maps_to(SDLK_UP, KMOD_NONE, COMMAND_MOVE_NORTH), "up arrow moves north");
    CHECK(maps_to(SDLK_DOWN, KMOD_NONE, COMMAND_MOVE_SOUTH), "down arrow moves south");
    CHECK(maps_to(SDLK_RIGHT, KMOD_NONE, COMMAND_MOVE_EAST), "right arrow moves east");
    CHECK(maps_to(SDLK_LEFT, KMOD_NONE, COMMAND_MOVE_WEST), "left arrow moves west");
    CHECK(maps_to(SDLK_SPACE, KMOD_NONE, COMMAND_DROP_BOMB), "space drops a bomb");
    CHECK(maps_to(SDLK_RETURN, KMOD_NONE, COMMAND_OPEN_DOOR), "enter opens a door");
    CHECK(maps_to(SDLK_p, KMOD_NONE, COMMAND_PAUSE), "p pauses");
    CHECK(maps_to(SDLK_s, KMOD_LCTRL, COMMAND_SAVE), "left ctrl+s saves");
    CHECK(maps_to(SDLK_s, KMOD_RCTRL, COMMAND_SAVE), "right ctrl+s saves");

    enum game_command command;
    CHECK_INT_EQ(input_command_of_key(keysym(SDLK_s, KMOD_NONE), &command), 0, "s alone does nothing");
    CHECK_INT_EQ(input_command_of_key(keysym(SDLK_a, KMOD_NONE), &command), 0, "an unused key does nothing");
}

static void push_key(SDLKey key) {
    SDL_Event event;

    memset(&event, 0, sizeof(event));
    event.type = SDL_KEYDOWN;
    event.key.type = SDL_KEYDOWN;
    event.key.state = SDL_PRESSED;
    event.key.keysym.sym = key;

    SDL_PushEvent(&event);
}

static void push_quit(void) {
    SDL_Event event;

    memset(&event, 0, sizeof(event));
    event.type = SDL_QUIT;

    SDL_PushEvent(&event);
}

static void drain_events(void) {
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
    }
}

static void test_reading_the_event_queue(void) {
    enum game_command commands[8];

    drain_events();
    push_key(SDLK_RIGHT);
    push_key(SDLK_a); /* not a command: skipped */
    push_key(SDLK_SPACE);
    push_quit();

    int count = input_read(commands, 8);

    CHECK_INT_EQ(count, 3, "one command per mapped key, plus the quit request");
    if (count == 3) {
        CHECK_INT_EQ(commands[0], COMMAND_MOVE_EAST, "commands keep the order of the keys (1)");
        CHECK_INT_EQ(commands[1], COMMAND_DROP_BOMB, "commands keep the order of the keys (2)");
        CHECK_INT_EQ(commands[2], COMMAND_QUIT, "closing the window asks to quit");
    }

    push_key(SDLK_UP);
    push_key(SDLK_DOWN);
    push_key(SDLK_LEFT);

    CHECK_INT_EQ(input_read(commands, 2), 2, "never more commands than room for them");
    CHECK_INT_EQ(input_read(commands, 2), 1, "the keys left over are read next time");
    CHECK_INT_EQ(commands[0], COMMAND_MOVE_WEST, "the left-over key is not lost");
}

void suite_input(void) {
    test_keys_are_mapped_to_commands();

    /* Headless video: SDL 1.2 delivers keyboard events only with video. */
    setenv("SDL_VIDEODRIVER", "dummy", 1);

    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
        CHECK(0, "SDL video (dummy driver) init failed");
        return;
    }

    test_reading_the_event_queue();

    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}
