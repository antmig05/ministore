CC = gcc

all: storage coordinator client

storage: storage.c utils.c
	$(CC) -Wall -Wextra storage.c utils.c -o storage

coordinator: coordinator.c utils.c
	$(CC) -Wall -Wextra coordinator.c utils.c -o coordinator

client: client.c utils.c 
	$(CC) -Wall -Wextra client.c utils.c -o client

clean:
	rm -f storage coordinator client

.PHONY: all clean
