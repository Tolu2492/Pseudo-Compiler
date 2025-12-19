CC = gcc
CFLAGS = -O2 -std=c11

all: lex parser vm

lex: lex.c
	$(CC) $(CFLAGS) -o lex lex.c

parser: parsercodegen.c
	$(CC) $(CFLAGS) -o parser parsercodegen.c

vm: vm.c
	$(CC) $(CFLAGS) -o vm vm.c

run: all
	./lex input.txt
	./parser
	./vm elf.txt
	
clean:
	rm -f lex parser vm
	rm -f tokens.txt elf.txt
