# hcc/Makefile - High-Code 编译器

CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
TARGET = hc.exe
OBJS = main.o debug.o platform.o datatype.o ast.o module.o parser.o typechecker.o codegen.o lexer.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS)
	@echo "hcc 编译完成: $(TARGET)"

main.o: main.cpp debug.h platform.h token.h datatype.h ast.h module.h parser.h typechecker.h codegen.h lexer.h
	$(CXX) $(CXXFLAGS) -c main.cpp

debug.o: debug.cpp debug.h
	$(CXX) $(CXXFLAGS) -c debug.cpp

platform.o: platform.cpp platform.h debug.h
	$(CXX) $(CXXFLAGS) -c platform.cpp

datatype.o: datatype.cpp datatype.h
	$(CXX) $(CXXFLAGS) -c datatype.cpp

ast.o: ast.cpp ast.h token.h datatype.h debug.h
	$(CXX) $(CXXFLAGS) -c ast.cpp

module.o: module.cpp module.h datatype.h debug.h platform.h
	$(CXX) $(CXXFLAGS) -c module.cpp

parser.o: parser.cpp parser.h token.h ast.h module.h debug.h
	$(CXX) $(CXXFLAGS) -c parser.cpp

typechecker.o: typechecker.cpp typechecker.h ast.h datatype.h platform.h debug.h
	$(CXX) $(CXXFLAGS) -c typechecker.cpp

codegen.o: codegen.cpp codegen.h ast.h datatype.h platform.h debug.h
	$(CXX) $(CXXFLAGS) -c codegen.cpp

lexer.o: lexer.cpp lexer.h token.h
	$(CXX) $(CXXFLAGS) -c lexer.cpp

clean:
	-del /Q *.o *.exe 2>nul || true

.PHONY: all clean