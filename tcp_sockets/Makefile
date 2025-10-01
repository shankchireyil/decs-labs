CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g

all: kv-server kv-client

kv-server: kv-server.c
	$(CC) $(CFLAGS) -o kv-server kv-server.c

kv-client: kv-client.c
	$(CC) $(CFLAGS) -o kv-client kv-client.c

clean:
	rm -f kv-server kv-client

.PHONY: all clean
