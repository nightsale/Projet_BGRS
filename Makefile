CC=gcc
CFLAGS=-Wall -Wextra -Werror -pedantic -std=c99 -fPIE -fstack-protector-all -D_FORTIFY_SOURCE=2 -Wconversion -Wshadow -Wformat=2
all: bgrs_app

bgrs_app: main.c fonction.c storage.c biblio.c
	$(CC) $(CFLAGS) -o bgrs_app main.c fonction.c storage.c biblio.c

clean:
	rm -f bgrs_app