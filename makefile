CC = gcc
CFLAGS = -Wall -Werror -std=c99 -fsanitize=undefined,address

nimd: nimd.o game.o server.o
	$(CC) $(CFLAGS) $^ -o $@

test1: test1.o game.o server.o
	$(CC) $(CFLAGS) $^ -o $@


nimd.o: nimd.c game.h server.h
	$(CC) $(CFLAGS) -c $< -o $@

game.o: game.c game.h server.h
	$(CC) $(CFLAGS) -c $< -o $@

server.o: server.c server.h
	$(CC) $(CFLAGS) -c $< -o $@

test1.o: test1.c server.h game.h
	$(CC) $(CFLAGS) -c $< -o $@


.PHONY: clean

clean:
	rm -f *.o 