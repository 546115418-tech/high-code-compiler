# HC Toolchain - 完整的编译工具链

HC Toolchain是一个完整的编译工具链，包含汇编器、高级语言编译器和链接器。

## 组件

### HASM - 汇编器
将x86汇编代码编译为目标文件或二进制文件。

### HC - 高级语言编译器
将High-Code语言编译为可执行文件。

### HLINK - 链接器
将多个目标文件链接为可执行二进制文件。

## 安装

### 从源码构建
```bash
git clone https://github.com/546115418-tech/high-code-compiler.git
cd high-code-compiler

# 使用 Make
make

# 或使用 PowerShell
./build.ps1

```
## 快速开始

### 1. 编写 HC 代码 (hello.hc)
```hc
print "Hello, World!"
var x <int> = 42
print x
print math::PI