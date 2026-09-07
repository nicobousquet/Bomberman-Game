#-------------------------------------------------------------------------------
# Test build for Bombeirb. Links the real game sources (minus main.c) with the
# test suites and runs them headless (no window/audio device required).
#-------------------------------------------------------------------------------
CC = gcc

SRCDIR = ../sources/src
INCDIR = ../sources/include

SDLCFLAGS  = `sdl-config --cflags`
SDLLDFLAGS = `sdl-config --libs`

CFLAGS  = -Wall -std=gnu99 -I$(INCDIR) $(SDLCFLAGS)
LDFLAGS = $(SDLLDFLAGS) -lSDL_image -lm

# All game sources except main.c (the test runner provides its own main).
GAME_SRC = $(filter-out $(SRCDIR)/main.c, $(wildcard $(SRCDIR)/*.c))
TEST_SRC = $(wildcard *.c)

RUNNER = test_runner

.PHONY: test coverage clean

test:
	$(CC) $(CFLAGS) $(TEST_SRC) $(GAME_SRC) $(LDFLAGS) -o $(RUNNER)
	./$(RUNNER)

# Best-effort line coverage of the game sources via gcov.
coverage:
	$(CC) $(CFLAGS) --coverage $(TEST_SRC) $(GAME_SRC) $(LDFLAGS) -o $(RUNNER)
	./$(RUNNER)
	gcov -o . $(GAME_SRC) | grep -A1 "File '.*/src/" || true

clean:
	rm -f $(RUNNER) *.gcda *.gcno *.gcov
