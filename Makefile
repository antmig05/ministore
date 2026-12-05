CC = gcc

all: storage coordinator client

storage: storage.c utils.c
	$(CC) -Wall storage.c utils.c -o storage

coordinator: coordinator.c utils.c
	$(CC) -Wall coordinator.c utils.c -o coordinator

client: client.c utils.c 
	$(CC) -Wall client.c utils.c -o client

clean:
	rm -f storage coordinator client

.PHONY: all clean
