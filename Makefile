CC     = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wno-unused-parameter -O2 -g -pthread
SRCDIR = src
TARGET = hex_chess_engine

SOURCES = \
	$(SRCDIR)/coords.c \
	$(SRCDIR)/bitboards.c \
	$(SRCDIR)/magics.c \
	$(SRCDIR)/board.c \
	$(SRCDIR)/movegen.c \
	$(SRCDIR)/zobrist.c \
	$(SRCDIR)/evaluation.c \
	$(SRCDIR)/evaluatemove.c \
	$(SRCDIR)/search.c \
	$(SRCDIR)/tt.c \
	$(SRCDIR)/fen.c \
	$(SRCDIR)/san.c \
	$(SRCDIR)/render.c \
	$(SRCDIR)/utils.c \
	$(SRCDIR)/uci.c

TEST_BIN = test_runner
TEST_SOURCES = $(filter-out $(SRCDIR)/uci.c, $(SOURCES)) tests/test_en_passant.c

all: $(TARGET)

$(TARGET): $(SOURCES)
	$(CC) $(CFLAGS) -o $@ $^

test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): $(TEST_SOURCES)
	$(CC) $(CFLAGS) -I$(SRCDIR) -o $@ $^

clean:
	rm -f $(TARGET) $(TARGET).exe $(TEST_BIN) $(TEST_BIN).exe

.PHONY: all clean test
