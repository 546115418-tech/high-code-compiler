# hasm/Makefile

CC = gcc
CFLAGS = -Wall -O2
LDFLAGS = -mwindows -e _main  # 指定入口点为main
TARGET = hasm.exe
OBJS = hasm.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $(TARGET) $(OBJS)
	@echo "hasm 编译完成: $(TARGET)"

hasm.o: hasm.cpp hasm.h
	$(CC) $(CFLAGS) -c hasm.cpp -o hasm.o

clean:
	-del /Q *.o *.exe 2>nul || rm -f *.o *.exe

.PHONY: all clean