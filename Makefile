CC=gcc
CFLAGS=-Wall -Wextra -Werror -g -pedantic -fPIE -fstack-protector-all -D_FORTIFY_SOURCE=2 -fsanitize=address -std=c99
all: bgrs_app

bgrs_app: main.c fonction.c storage.c biblio.c
	$(CC) $(CFLAGS) -o bgrs_app main.c fonction.c storage.c biblio.c

clean:
	rm -f bgrs_app