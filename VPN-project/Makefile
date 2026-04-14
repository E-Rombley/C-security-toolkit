CC = gcc
CFLAGS = -Wall -g

all: server client

server: server.o tun.o
	$(CC) $(CFLAGS) -o server server.o tun.o

client: client.o tun.o
	$(CC) $(CFLAGS) -o client client.o tun.o

server.o: server.c tun.h
	$(CC) $(CFLAGS) -c server.c

client.o: client.c tun.h
	$(CC) $(CFLAGS) -c client.c

tun.o: tun.c tun.h
	$(CC) $(CFLAGS) -c tun.c

clean:
	rm -f *.o server client

.PHONY: all clean
