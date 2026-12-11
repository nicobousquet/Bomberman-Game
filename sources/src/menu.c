#include "../include/menu.h"
#include "../include/window.h"
#include "../include/sprites.h"
#include "../include/misc.h"
#include "../include/constant.h"
#include "../include/sound.h"
#include <SDL/SDL.h>
#include <assert.h>

#define IMG_MENU_TITLE    "sprite/menu_title.png"
#define IMG_MENU_VICTORY  "sprite/menu_victory.png"
#define IMG_MENU_DEFEAT   "sprite/menu_defeat.png"
#define IMG_MENU_NEW      "sprite/menu_new.png"
#define IMG_MENU_CONTINUE "sprite/menu_continue.png"
#define IMG_MENU_REPLAY   "sprite/menu_replay.png"
#define IMG_MENU_QUIT     "sprite/menu_quit.png"
#define IMG_MENU_HINT     "sprite/menu_hint.png"

#define MENU_TITLE_Y       70
#define MENU_OPTIONS_Y    210
#define MENU_OPTION_STEP   70
#define MENU_HIGHLIGHT_W  440
#define MENU_FRAME_DELAY   20
#define MENU_MAX_ENTRIES    3

/**
 * @brief A selectable entry: its label image and the choice it maps to.
 */
struct menu_entry {
    SDL_Surface *label;
    enum menu_choice choice;
};

static void blit_centered(SDL_Surface *window, SDL_Surface *surface, int y) {
    window_display_image(window, surface, (window->w - surface->w) / 2, y);
}

/**
 * @brief Shared selection screen: draws a title and a vertical list of options
 * with a highlight bar, handles keyboard navigation (with sounds), and returns
 * the chosen entry.
 */
static enum menu_choice run_selection(SDL_Surface *window, SDL_Surface *title,
                                      SDL_Surface *hint, struct menu_entry *entries,
                                      int num_entries) {
    Uint32 background = SDL_MapRGB(window->format, 30, 30, 46);
    Uint32 highlight = SDL_MapRGB(window->format, 210, 90, 40);

    int selected = 0;
    int running = 1;
    enum menu_choice result = MENU_QUIT;

    while (running) {

        SDL_FillRect(window, NULL, background);

        blit_centered(window, title, MENU_TITLE_Y);

        for (int i = 0; i < num_entries; i++) {
            int y = MENU_OPTIONS_Y + i * MENU_OPTION_STEP;

            if (i == selected) {
                SDL_Rect bar;
                bar.x = (Sint16) ((window->w - MENU_HIGHLIGHT_W) / 2);
                bar.y = (Sint16) (y - 10);
                bar.w = (Uint16) MENU_HIGHLIGHT_W;
                bar.h = (Uint16) (entries[i].label->h + 20);
                SDL_FillRect(window, &bar, highlight);
            }

            blit_centered(window, entries[i].label, y);
        }

        blit_centered(window, hint, window->h - 50);

        window_refresh(window);

        SDL_Event event;

        while (SDL_PollEvent(&event)) {

            if (event.type == SDL_QUIT) {
                result = MENU_QUIT;
                running = 0;

            } else if (event.type == SDL_KEYDOWN) {

                switch (event.key.keysym.sym) {

                    case SDLK_UP:
                        selected = (selected - 1 + num_entries) % num_entries;
                        sound_play(SOUND_MENU_MOVE);
                        break;

                    case SDLK_DOWN:
                        selected = (selected + 1) % num_entries;
                        sound_play(SOUND_MENU_MOVE);
                        break;

                    case SDLK_RETURN:
                    case SDLK_KP_ENTER:
                    case SDLK_SPACE:
                        sound_play(SOUND_MENU_SELECT);
                        result = entries[selected].choice;
                        running = 0;
                        break;

                    case SDLK_ESCAPE:
                    case SDLK_q:
                        result = MENU_QUIT;
                        running = 0;
                        break;

                    default:
                        break;
                }
            }
        }

        SDL_Delay(MENU_FRAME_DELAY);
    }

    return result;
}

enum menu_choice menu_run(SDL_Surface *window, int has_save) {
    assert(window);

    SDL_Surface *title = image_load(IMG_MENU_TITLE);
    SDL_Surface *img_new = image_load(IMG_MENU_NEW);
    SDL_Surface *img_continue = image_load(IMG_MENU_CONTINUE);
    SDL_Surface *img_quit = image_load(IMG_MENU_QUIT);
    SDL_Surface *hint = image_load(IMG_MENU_HINT);

    struct menu_entry entries[MENU_MAX_ENTRIES];
    int num_entries = 0;

    entries[num_entries].label = img_new;
    entries[num_entries].choice = MENU_NEW_GAME;
    num_entries++;

    if (has_save) {
        entries[num_entries].label = img_continue;
        entries[num_entries].choice = MENU_CONTINUE;
        num_entries++;
    }

    entries[num_entries].label = img_quit;
    entries[num_entries].choice = MENU_QUIT;
    num_entries++;

    enum menu_choice result = run_selection(window, title, hint, entries, num_entries);

    SDL_FreeSurface(title);
    SDL_FreeSurface(img_new);
    SDL_FreeSurface(img_continue);
    SDL_FreeSurface(img_quit);
    SDL_FreeSurface(hint);

    return result;
}

enum menu_choice end_screen_run(SDL_Surface *window, int victory) {
    assert(window);

    SDL_Surface *title = image_load(victory ? IMG_MENU_VICTORY : IMG_MENU_DEFEAT);
    SDL_Surface *img_replay = image_load(IMG_MENU_REPLAY);
    SDL_Surface *img_quit = image_load(IMG_MENU_QUIT);
    SDL_Surface *hint = image_load(IMG_MENU_HINT);

    // Announce the outcome as the screen appears.
    sound_play(victory ? SOUND_WIN : SOUND_LOSE);

    struct menu_entry entries[2];

    entries[0].label = img_replay;
    entries[0].choice = MENU_NEW_GAME;
    entries[1].label = img_quit;
    entries[1].choice = MENU_QUIT;

    enum menu_choice result = run_selection(window, title, hint, entries, 2);

    SDL_FreeSurface(title);
    SDL_FreeSurface(img_replay);
    SDL_FreeSurface(img_quit);
    SDL_FreeSurface(hint);

    return result;
}
