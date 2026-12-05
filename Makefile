CC = gcc

all: storage coordinator client

storage: storage.c
	$(CC) -Wall storage.c -o storage

coordinator: coordinator.c
	$(CC) -Wall coordinator.c -o coordinator

client: client.c
	$(CC) -Wall client.c -o client

clean:
	rm -f storage coordinator client

.PHONY: all clean
