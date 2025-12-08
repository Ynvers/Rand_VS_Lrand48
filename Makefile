CC = gcc
CFLAGS = -Wall -Wextra -pthread -O2
SRC_DIR = src
DATA_DIR = data

all: client server

client: $(SRC_DIR)/client.c $(SRC_DIR)/common.h
	$(CC) $(CFLAGS) -o client.out $(SRC_DIR)/client.c

server: $(SRC_DIR)/server.c $(SRC_DIR)/common.h $(SRC_DIR)/plot_graphe.c
	$(CC) $(CFLAGS) -o server.out $(SRC_DIR)/server.c $(SRC_DIR)/plot_graphe.c

clean:
	rm -f *.out
