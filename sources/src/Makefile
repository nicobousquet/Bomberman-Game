#-------------------------------------------------------------------------------
# This file is part of Bombeirb.
# Copyright (C) 2018 by Laurent Réveillère
#-------------------------------------------------------------------------------
CC = gcc


SDLCFLAGS = `sdl-config  --cflags`
SDLLDFLAGS = `sdl-config --libs` 

CFLAGS = -Wall -Wextra -Wpedantic -O0 -g -std=gnu99 -I../include/ $(SDLCFLAGS)
LDFLAGS = $(SDLLDFLAGS) -lSDL_image -lm

SRC  = $(wildcard $(SRCDIR)/*.c)
OBJ  = $(SRC:$(SRCDIR)/%.c=$(OBJDIR)/%.o)

.PHONY: all 
all : $(BINDIR)/$(EXEC) 

ifndef SRCDIR
	$(error SRCDIR is not set)
endif

ifndef OBJDIR
	$(error OBJDIR is not set)
endif

ifndef BINDIR
	$(error BINDIR is not set)
endif

ifndef EXEC
	$(error EXEC is not set)
endif

$(BINDIR)/$(EXEC) : $(OBJ)
	$(CC) -o $@ $(OBJ) $(LDFLAGS)

# -MMD writes $(OBJDIR)/%.d (the headers each object includes) while compiling;
# -MP adds empty targets for them so a deleted header does not break the build.
DEPFLAGS = -MMD -MP

$(OBJDIR)/%.o : $(SRCDIR)/%.c
	$(CC) -c $(CFLAGS) $(DEPFLAGS) -o $@ $<

-include $(OBJ:.o=.d)
