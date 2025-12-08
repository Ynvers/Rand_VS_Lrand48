CC = gcc
CFLAGS = -Wall -Wextra -pthread -O2
SRC_DIR = src
BIN_DIR = bin
DATA_DIR = data

all: $(BIN_DIR)/client $(BIN_DIR)/server

$(BIN_DIR)/client: $(SRC_DIR)/client.c $(SRC_DIR)/common.h | $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $(SRC_DIR)/client.c

$(BIN_DIR)/server: $(SRC_DIR)/server.c $(SRC_DIR)/common.h $(SRC_DIR)/plot_graphe.c | $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $(SRC_DIR)/server.c $(SRC_DIR)/plot_graphe.c

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

clean:
	rm -f $(BIN_DIR)/* *.out
