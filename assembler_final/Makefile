CC     = gcc
CFLAGS = -Wall -Wextra -std=c99

ifeq ($(DEBUG), 1)
    CFLAGS += -g -O0 -DDEBUG
else
    CFLAGS += -O2 -DNDEBUG
endif

assembler: main.o lexer.o
	$(CC) $(CFLAGS) main.o lexer.o -o assembler

main.o: main.c lexer.h
	$(CC) $(CFLAGS) -c main.c   -o main.o

lexer.o: lexer.c lexer.h
	$(CC) $(CFLAGS) -c lexer.c -o lexer.o

clean:
	rm -f assembler main.o lexer.o

