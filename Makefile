all: main.c
	gcc main.c -lm -o stegano -ggdb

run: all
	./stegano encode
	./stegano decode
	head -n1 message.txt
	hexdump before.bin | head
	hexdump after.bin | head
