CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11 -D_GNU_SOURCE -O2
TARGET = systrace
SRC = src/main.c

all: ${TARGET}

${TARGET}: ${SRC}
	${CC} ${CFLAGS} -o ${TARGET} ${SRC}

run: $(TARGET)
	@./$(TARGET) ls src

clean:
	rm -f ${TARGET}

.PHONY: all clean