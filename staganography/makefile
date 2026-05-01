OBJ:=$(patsubst %.c, %.o,$(wildcard *.c))
target.exe:$(OBJ)
	gcc -o $@ $^
clean:
	rm *.o *.exe