CC = gcc
CFLAGS = -Wall -Wextra -pthread -std=c99
LDFLAGS = -pthread

TARGET_ARENA = arena_server
TARGET_FIGHT = fighter_client
SRC_ARENA = arena_server.c
SRC_FIGHT = fighter_client.c
OBJ_ARENA = $(SRC_ARENA:.c=.o)
OBJ_FIGHT = $(SRC_FIGHT:.c=.o)

ifeq ($(DEBUG),1)
CFLAGS += -DDEBUG -g
endif

.PHONY: all clean clean_fifos clean_all

all: $(TARGET_ARENA) $(TARGET_FIGHT)

$(TARGET_ARENA): $(OBJ_ARENA)
	$(CC) $(OBJ_ARENA) -o $@ $(LDFLAGS)

$(TARGET_FIGHT): $(OBJ_FIGHT)
	$(CC) $(OBJ_FIGHT) -o $@ $(LDFLAGS)

%.o: %.c quadffa.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ_ARENA) $(OBJ_FIGHT) $(TARGET_ARENA) $(TARGET_FIGHT)

clean_fifos:
	rm -f /tmp/quadffa_in_* /tmp/quadffa_out_*

clean_all: clean clean_fifos
