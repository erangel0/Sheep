CC     = gcc
CFLAGS = -Wall -Wextra -g
TARGET = sheep
OBJS   = main.o tokenize.o pipeline.o

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $<

main.o: main.c tokenize.h pipeline.h
tokenize.o: tokenize.c tokenize.h
pipeline.o: pipeline.c pipeline.h tokenize.h

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: clean