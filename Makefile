# 主Makefile for High-Code Toolchain
# 编译整个工具链：hcc (编译器), hasm (汇编器), hlink (链接器)

.PHONY: all clean hcc hasm hlink

# 编译器设置
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
CC = gcc
CFLAGS = -Wall -O2

# 目录定义
HCC_DIR = hcc
HASM_DIR = hasm
HLINK_DIR = hlink

# 目标文件
all: hcc hasm hlink
	@echo "========================================"
	@echo "High-Code Toolchain 编译完成!"
	@echo "  hcc.exe    - High-Code 编译器"
	@echo "  hasm.exe   - 汇编器"
	@echo "  hlink.exe  - 链接器"
	@echo "========================================"

# 编译 hcc (编译器)
hcc:
	@echo "编译 High-Code 编译器 (hcc)..."
	$(MAKE) -C $(HCC_DIR) -f Makefile

# 编译 hasm (汇编器)
hasm:
	@echo "编译 HASM 汇编器..."
	$(MAKE) -C $(HASM_DIR) -f Makefile

# 编译 hlink (链接器)
hlink:
	@echo "编译 HLINK 链接器..."
	$(MAKE) -C $(HLINK_DIR) -f Makefile

# 清理所有
clean:
	@echo "清理所有..."
	-if exist $(HCC_DIR)\*.o del /Q $(HCC_DIR)\*.o
	-if exist $(HCC_DIR)\*.exe del /Q $(HCC_DIR)\*.exe
	-if exist $(HCC_DIR)\hc.exe del /Q $(HCC_DIR)\hc.exe
	-if exist $(HASM_DIR)\*.o del /Q $(HASM_DIR)\*.o
	-if exist $(HASM_DIR)\*.exe del /Q $(HASM_DIR)\*.exe
	-if exist $(HLINK_DIR)\obj\*.o del /Q $(HLINK_DIR)\obj\*.o
	-if exist $(HLINK_DIR)\bin\*.exe del /Q $(HLINK_DIR)\bin\*.exe
	@echo "清理完成"

# 安装（复制到bin目录）
install: all
	@echo "安装到 bin 目录..."
	-if not exist bin mkdir bin
	copy $(HCC_DIR)\hc.exe bin\
	copy $(HASM_DIR)\hasm.exe bin\
	copy $(HLINK_DIR)\bin\hlink.exe bin\
	@echo "安装完成"

# 测试
test: all
	@echo "运行测试..."
	$(HCC_DIR)\hc.exe --help