CC := gcc
CFLAGS := -std=c99 -Wall -Wextra -g -pthread

mini-redis: mini-redis.c map.c map.h
	$(CC) $(CFLAGS) -o $@ mini-redis.c map.c

clean:
	rm -f mini-redis

.PHONY: clean
