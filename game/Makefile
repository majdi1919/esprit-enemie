prog: main.o sources.o
	gcc main.o sources.o -o prog -lSDL2 -lSDL2_image -lSDL2_ttf -g
 
main.o: main.c header.h
	gcc -c main.c -g
 
sources.o: sources.c header.h
	gcc -c sources.c -g
