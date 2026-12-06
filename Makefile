CC = gcc
CFLAGS = -Wall -Wextra -Og -g -std=c17

.PHONY: all server client clean

# Default target 
all: server client

# Compiling server
server:
	$(CC) $(CFLAGS) src/server.c src/utils.c src/protocols/impl/lenmsgproto.c src/serializers/impl/kvserializer.c -o out/server

# Compiling client
client:
	$(CC) $(CFLAGS) test/test_client.c src/utils.c -o out/test_client

clean:
	rm -rf out/*
