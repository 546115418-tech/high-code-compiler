# hlink/Makefile - HLINK 链接器

CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -Iinclude
TARGET = bin/hlink.exe
OBJDIR = obj
OBJS = $(OBJDIR)/main.o $(OBJDIR)/linker.o $(OBJDIR)/coff_loader.o $(OBJDIR)/elf_loader.o $(OBJDIR)/utils.o

all: $(TARGET)

$(TARGET): $(OBJS)
	@if not exist bin mkdir bin
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS)
	@echo "hlink 编译完成: $(TARGET)"

$(OBJDIR)/main.o: src/main.cpp include/linker.h include/elf.h include/coff.h
	@if not exist $(OBJDIR) mkdir $(OBJDIR)
	$(CXX) $(CXXFLAGS) -c src/main.cpp -o $@

$(OBJDIR)/linker.o: src/linker.cpp include/linker.h include/elf.h include/coff.h include/types.h
	$(CXX) $(CXXFLAGS) -c src/linker.cpp -o $@

$(OBJDIR)/coff_loader.o: src/coff_loader.cpp include/linker.h include/coff.h
	$(CXX) $(CXXFLAGS) -c src/coff_loader.cpp -o $@

$(OBJDIR)/elf_loader.o: src/elf_loader.cpp include/linker.h include/elf.h
	$(CXX) $(CXXFLAGS) -c src/elf_loader.cpp -o $@

$(OBJDIR)/utils.o: src/utils.cpp include/linker.h include/elf.h include/coff.h
	$(CXX) $(CXXFLAGS) -c src/utils.cpp -o $@

clean:
	-del /Q $(OBJDIR)\*.o 2>nul || true
	-del /Q bin\*.exe 2>nul || true

.PHONY: all clean