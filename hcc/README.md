# High-Code Compiler (LLVM Backend)

High-Code 编译器 v2.0 - 一个简单的高级语言编译器，使用 LLVM IR 作为后端。

## 项目结构

```
.
├── token.h           # Token 类型定义
├── datatype.h/cpp    # 数据类型定义和转换
├── debug.h/cpp       # 调试配置和日志记录
├── platform.h/cpp    # 平台抽象层
├── ast.h/cpp         # AST（抽象语法树）节点定义
├── module.h/cpp      # 模块系统
├── parser.h/cpp      # 语法分析器
├── typechecker.h/cpp # 类型检查器
├── codegen.h/cpp     # LLVM IR 代码生成器
├── lexer.h/cpp       # 词法分析器
├── main.cpp          # 主程序入口
├── Makefile          # 构建脚本
└── README.md         # 项目说明
```

## 编译

使用 Makefile 编译：

```bash
make
```

或者手动编译：

```bash
g++ -std=c++17 -Wall -Wextra -o hc \
    main.cpp debug.cpp platform.cpp datatype.cpp ast.cpp \
    module.cpp parser.cpp typechecker.cpp codegen.cpp lexer.cpp
```

## 依赖

- **Clang**: 用于编译生成的 LLVM IR 代码
- 可选: LLVM 工具链 (llc, opt 等)

### 安装依赖

**Ubuntu/Debian:**
```bash
sudo apt-get install clang llvm
```

**macOS:**
```bash
xcode-select --install
```

**Windows:**
下载并安装 LLVM: https://releases.llvm.org/

## 使用方法

```bash
./hc <input-file> [-o output] [-d]
```

### 选项

- `-o, --output <file>` - 指定输出文件名
- `-d, --debug` - 启用调试日志记录到 debug.lst
- `-h, --help` - 显示帮助信息

### 语言语法

```
print "text"             # 输出文本
var name <type>          # 变量声明
import "file" [as name]  # 导入模块
include "file"           # 包含文件
module::symbol           # 访问模块符号
```

### 支持的数据类型

- `<int>` - 64位整数
- `<float>` - 双精度浮点数
- `<string>` - 字符串
- `<bool>` - 布尔值

## 示例

```hc
# 变量声明
var x <int> = 42
var pi <float> = 3.14159

# 输出
print "Hello, World!"
print x
print pi

# 模块访问
print math::PI
```

## 编译流程

1. **词法分析**: 源代码 → Token 序列
2. **语法分析**: Token 序列 → AST
3. **类型检查**: 验证类型正确性
4. **代码生成**: AST → LLVM IR
5. **后端编译**: LLVM IR → 可执行文件 (使用 clang)

## 生成的 LLVM IR

编译器生成标准的 LLVM IR 中间代码，例如：

```llvm
; High-Code Compiler Generated LLVM IR
; Target: Linux x64

target triple = "x86_64-pc-linux-gnu"

; External function declarations
declare i32 @printf(i8*, ...)
declare i32 @puts(i8*)

; Main function
define i32 @main() {
entry:
  %0 = call i32 @puts(i8* @.str.0)
  ret i32 0
}

@.str.0 = private unnamed_addr constant [14 x i8] c"Hello, World!\00", align 1
```

## 清理

```bash
make clean
```

## 模块说明

### token.h
定义 Token 类型和 Token 结构体。

### datatype.h/cpp
定义数据类型枚举和类型转换工具函数。

### debug.h/cpp
提供调试日志功能，支持条件编译时日志记录。

### platform.h/cpp
平台抽象层，封装不同操作系统（Windows/Linux/macOS）的差异。

### ast.h/cpp
定义抽象语法树节点类层次结构。

### module.h/cpp
实现模块系统，支持模块扫描和符号导出。

### parser.h/cpp
递归下降语法分析器，将 Token 序列转换为 AST。

### typechecker.h/cpp
类型检查器，验证程序中的类型正确性。

### codegen.h/cpp
LLVM IR 代码生成器，将 AST 转换为 LLVM 中间表示。

### lexer.h/cpp
词法分析器，将源代码转换为 Token 序列。

### main.cpp
程序入口，协调编译流程的各个阶段。

## 与 NASM 后端的区别

| 特性 | NASM 后端 | LLVM 后端 |
|------|-----------|-----------|
| 目标代码 | x64 汇编 | LLVM IR |
| 可移植性 | 平台相关 | 跨平台 |
| 优化 | 手动 | LLVM 优化器 |
| 依赖 | NASM + 链接器 | Clang/LLVM |
| 调试信息 | 有限 | 完整 DWARF |

## 许可证

MIT License
