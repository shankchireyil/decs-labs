CC = gcc
CFLAGS = -Wall -Wextra -std=c99
# CFLAGS = -Wall -Wextra

all: server client

server: server.c
	$(CC) $(CFLAGS) -o server server.c

client: client.c
	$(CC) $(CFLAGS) -o client client.c

clean:
	rm -f server client
	rm -rf /tmp/rpc

.PHONY: all clean