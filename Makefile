CC := gcc
CFLAGS := -std=c99 -Wall -Wextra -g -pthread

mini-redis: mini-redis.c store.c store.h commands.c commands.h connection.c connection.h server_threaded.c server.h map.c map.h
	$(CC) $(CFLAGS) -o $@ mini-redis.c store.c commands.c connection.c server_threaded.c map.c

clean:
	rm -f mini-redis

.PHONY: clean
