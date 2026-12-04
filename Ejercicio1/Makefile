CC = clang

build:
	$(CC) src/juego.c \
	-Ilib \
	lib/libraylib.a \
	-framework Cocoa \
	-framework IOKit \
	-framework OpenGL \
	-framework CoreVideo \
	-o bin/game