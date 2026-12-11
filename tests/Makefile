#-------------------------------------------------------------------------------
# Test build for Bombeirb. Links the real game sources (minus main.c) with the
# test suites and runs them headless (no window/audio device required).
#-------------------------------------------------------------------------------
CC = gcc

SRCDIR = ../sources/src
INCDIR = ../sources/include

SDLCFLAGS  = `sdl-config --cflags`
SDLLDFLAGS = `sdl-config --libs`

# Same warnings and standard as the game (sources/src/Makefile, CMakeLists.txt).
CFLAGS  = -Wall -Wextra -Wpedantic -std=gnu99 -I$(INCDIR) $(SDLCFLAGS)
LDFLAGS = $(SDLLDFLAGS) -lSDL_image -lm

# All game sources except main.c (the test runner provides its own main).
GAME_SRC = $(filter-out $(SRCDIR)/main.c, $(wildcard $(SRCDIR)/*.c))
TEST_SRC = $(wildcard *.c)

RUNNER = test_runner

.PHONY: test coverage clean

test:
	$(CC) $(CFLAGS) $(TEST_SRC) $(GAME_SRC) $(LDFLAGS) -o $(RUNNER)
	./$(RUNNER)

# Line coverage of the logic modules via gcov. Sources are compiled to object
# files in this directory so the .gcno files land where gcov can find them.
LOGIC_MODULES = events input game direction timer player bomb_node monster_node map map_bombs map_player monster_ai pathfinding

coverage:
	$(CC) $(CFLAGS) --coverage -c $(TEST_SRC) $(GAME_SRC)
	$(CC) --coverage *.o $(LDFLAGS) -o $(RUNNER)
	./$(RUNNER)
	@echo "=== Couverture (lignes) des modules de logique ==="
	@for f in $(LOGIC_MODULES); do \
		pct=$$(gcov -n $$f.c 2>/dev/null | grep -m1 "Lines executed" | sed 's/.*:\([0-9.]*\)%.*/\1/'); \
		printf "  %-16s %s%%\n" "$$f.c" "$${pct:-n/a}"; \
	done

clean:
	rm -f $(RUNNER) *.o *.gcda *.gcno *.gcov
