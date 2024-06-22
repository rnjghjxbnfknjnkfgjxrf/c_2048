main.exe:
	gcc .\main.c -o main.exe -Wall -I include/ -L lib/ -lraylib -lopengl32 -lgdi32 -lwinmm -g