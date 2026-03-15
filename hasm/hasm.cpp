// 在文件开头添加这些宏定义以禁用安全警告
#define _CRT_SECURE_NO_WARNINGS
#define _CRT_NONSTDC_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <ctype.h>
#include <errno.h>

// Windows特定头文件
#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>
#include <pthread.h>
#endif

// COFF 结构定义（兼容 32 位程序）
#pragma pack(push, 1)
typedef struct {
    uint16_t Machine;
    uint16_t NumberOfSections;
    uint32_t TimeDateStamp;
    uint32_t PointerToSymbolTable;
    uint32_t NumberOfSymbols;
    uint16_t SizeOfOptionalHeader;
    uint16_t Characteristics;
} COFFHeader;

typedef struct {
    uint8_t Name[8];
    uint32_t VirtualSize;
    uint32_t VirtualAddress;
    uint32_t SizeOfRawData;
    uint32_t PointerToRawData;
    uint32_t PointerToRelocations;
    uint32_t PointerToLineNumbers;
    uint16_t NumberOfRelocations;
    uint16_t NumberOfLineNumbers;
    uint32_t Characteristics;
} SectionHeader;
#pragma pack(pop)

// 使用const char*来避免字符串字面量警告
typedef struct {
    const char* key;
    uint8_t value;
} OpcodeEntry;

OpcodeEntry opcodeMap[] = {
    {"MOV", 0xB0}, {"MOVW", 0xBA}, {"ADD", 0x04}, {"SUB", 0x2C},
    {"INC", 0x40}, {"DEC", 0x48}, {"JMP", 0xEB}, {"CMP", 0x3C},
    {"JE", 0x74}, {"JNE", 0x75}, {"INT", 0xCD}, {"RET", 0xC3},
    {"NOP", 0x90}, {"PUSH", 0x50}, {"POP", 0x58}, {"CALL", 0xE8},
    {"XOR", 0x30}, {NULL, 0}
};

typedef struct {
    const char* key;
    uint8_t value;
} RegisterEntry;

RegisterEntry registerMap[] = {
    // 8位寄存器
    {"AL", 0x00}, {"BL", 0x03}, {"CL", 0x01}, {"DL", 0x02},
    {"AH", 0x04}, {"BH", 0x07}, {"CH", 0x05}, {"DH", 0x06},
    // 16位寄存器
    {"AX", 0x00}, {"BX", 0x03}, {"CX", 0x01}, {"DX", 0x02},
    // 32位寄存器（新增）
    {"EAX", 0x00}, {"EBX", 0x03}, {"ECX", 0x01}, {"EDX", 0x02},
    {"ESP", 0x04}, {"EBP", 0x05}, {"ESI", 0x06}, {"EDI", 0x07},
    {NULL, 0}
};

// 汇编结果结构体
typedef struct {
    uint8_t* machineCode;
    size_t machineCodeSize;
    uint8_t* dataBytes;
    size_t dataBytesSize;
    char** listing;
    size_t listingCount;
    int error;
    char* errorMsg;
} AssemblyResult;

// 第一遍扫描数据结构
typedef struct {
    char** symTableKeys;
    uint32_t* symTableValues;
    size_t symTableSize;
    
    char** constTableKeys;
    uint32_t* constTableValues;
    size_t constTableSize;
    
    uint8_t** dataSeg;
    size_t* dataSegSizes;
    size_t dataSegCount;
    
    uint32_t dataAddr;
    char** codeLines;
    size_t codeLinesCount;
    uint32_t codeAddr;
    
    char** dataLabelKeys;
    uint32_t* dataLabelValues;
    size_t dataLabelCount;
    
    char** globalSyms;
    size_t globalSymsCount;
} FirstPassData;

// 全局配置
typedef struct {
    char* outputFile;
    char* outputDir;
    char* format;
    int verbose;
    int help;
    int list;
    int parallel;
    char** inputFiles;
    int inputCount;
} Config;

// 函数声明
uint8_t getOpcodeValue(const char* opcode);
uint8_t getRegisterValue(const char* reg);
int fileExists(const char* filename);
char** readSourceFile(const char* filename, size_t* lineCount);
uint32_t calculateInstructionSize(char** fields, int fieldCount);
uint8_t parseImmediate(const char* s);
int parseImmediate32(const char* s, uint8_t* result);
int parseImmediateOrSymbol32(const char* s, FirstPassData* firstPass, uint8_t* result);
AssemblyResult assembleFile(const char* inputFile, const char* format, int verbose, int generateListing);
int writeCOFFFile(const char* filename, uint8_t* code, size_t codeSize, uint8_t* data, size_t dataSize);
int writeRawFile(const char* filename, uint8_t* data, size_t dataSize);
int writeListingFile(const char* filename, char** lines, size_t lineCount);
void freeAssemblyResult(AssemblyResult* result);
void freeFirstPassData(FirstPassData* data);
char* custom_strdup(const char* s);
void toUpper(char* str);
void trim(char* str);
char** splitString(const char* str, const char* delim, int* count);
void freeStringArray(char** arr, int count);
int isWhitespace(char c);
FirstPassData firstPassScan(char** lines, size_t lineCount);
int assembleInstruction(const char* line, uint32_t address, FirstPassData* firstPass, uint8_t* code, int* codeSize);

// 工具函数
char* custom_strdup(const char* s) {
    size_t len = strlen(s) + 1;
    char* copy = (char*)malloc(len);
    if (copy) memcpy(copy, s, len);
    return copy;
}

void toUpper(char* str) {
    for (int i = 0; str[i]; i++) {
        str[i] = toupper(str[i]);
    }
}

void toLower(char* str) {
    for (int i = 0; str[i]; i++) {
        str[i] = tolower(str[i]);
    }
}

void trim(char* str) {
    int i = 0, j = 0;
    while (str[i] && isWhitespace(str[i])) i++;
    
    while (str[i]) {
        str[j++] = str[i++];
    }
    str[j] = '\0';
    
    while (j > 0 && isWhitespace(str[j - 1])) {
        str[--j] = '\0';
    }
}

int isWhitespace(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

char** splitString(const char* str, const char* delim, int* count) {
    char* copy = custom_strdup(str);
    char** result = NULL;
    int capacity = 0;
    *count = 0;
    
    char* token = strtok(copy, delim);
    while (token) {
        if (*count >= capacity) {
            capacity = capacity == 0 ? 4 : capacity * 2;
            result = (char**)realloc(result, capacity * sizeof(char*));
        }
        result[(*count)++] = custom_strdup(token);
        token = strtok(NULL, delim);
    }
    
    free(copy);
    return result;
}

void freeStringArray(char** arr, int count) {
    if (arr) {
        for (int i = 0; i < count; i++) {
            free(arr[i]);
        }
        free(arr);
    }
}

// 查找操作码
uint8_t getOpcodeValue(const char* opcode) {
    for (int i = 0; opcodeMap[i].key != NULL; i++) {
        if (strcmp(opcodeMap[i].key, opcode) == 0) {
            return opcodeMap[i].value;
        }
    }
    return 0;
}

// 查找寄存器值
uint8_t getRegisterValue(const char* reg) {
    for (int i = 0; registerMap[i].key != NULL; i++) {
        if (strcmp(registerMap[i].key, reg) == 0) {
            return registerMap[i].value;
        }
    }
    return 0;
}

// 检查文件是否存在
int fileExists(const char* filename) {
#ifdef _WIN32
    DWORD fileAttrib = GetFileAttributesA(filename);
    return (fileAttrib != INVALID_FILE_ATTRIBUTES && 
            !(fileAttrib & FILE_ATTRIBUTE_DIRECTORY));
#else
    struct stat st;
    return stat(filename, &st) == 0 && (st.st_mode & S_IFREG);
#endif
}

// 读取源文件
char** readSourceFile(const char* filename, size_t* lineCount) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        return NULL;
    }
    
    char** lines = NULL;
    size_t capacity = 0;
    *lineCount = 0;
    char buffer[1024];
    
    while (fgets(buffer, sizeof(buffer), file)) {
        // 移除换行符
        size_t len = strlen(buffer);
        if (len > 0 && buffer[len - 1] == '\n') {
            buffer[len - 1] = '\0';
        }
        
        if (*lineCount >= capacity) {
            capacity = capacity == 0 ? 16 : capacity * 2;
            lines = (char**)realloc(lines, capacity * sizeof(char*));
        }
        
        lines[(*lineCount)++] = custom_strdup(buffer);
    }
    
    fclose(file);
    return lines;
}

// 计算指令大小
uint32_t calculateInstructionSize(char** fields, int fieldCount) {
    if (fieldCount == 0) return 0;
    
    char* mnemonic = fields[0];
    
    if (strcmp(mnemonic, "MOV") == 0) {
        if (fieldCount >= 3) {
            if (fields[1][0] == 'E' && fields[2][0] == 'E') {
                return 2; // MOV reg32, reg32
            } else if (fields[1][0] == 'E') {
                return 5; // MOV reg32, imm32
            }
        }
        return 2;
    } else if (strcmp(mnemonic, "PUSH") == 0) {
        if (fieldCount >= 2) {
            if (fields[1][0] == 'E') {
                return 1; // PUSH reg32
            }
            return 5; // PUSH imm32
        }
    } else if (strcmp(mnemonic, "CALL") == 0) {
        return 5;
    } else if (strcmp(mnemonic, "INT") == 0 ||
               strcmp(mnemonic, "RET") == 0 ||
               strcmp(mnemonic, "NOP") == 0) {
        return 1;
    } else if (strcmp(mnemonic, "XOR") == 0) {
        if (fieldCount >= 3 && strcmp(fields[1], fields[2]) == 0) {
            return 2; // XOR reg, reg
        }
    }
    
    return 2; // 默认
}

// 解析8位立即数
uint8_t parseImmediate(const char* s) {
    char* copy = custom_strdup(s);
    trim(copy);
    
    uint8_t result = 0;
    if (strncmp(copy, "0x", 2) == 0) {
        result = (uint8_t)strtoul(copy + 2, NULL, 16);
    } else if (strlen(copy) > 0 && 
               (copy[strlen(copy) - 1] == 'h' || copy[strlen(copy) - 1] == 'H')) {
        copy[strlen(copy) - 1] = '\0';
        result = (uint8_t)strtoul(copy, NULL, 16);
    } else {
        result = (uint8_t)strtoul(copy, NULL, 10);
    }
    
    free(copy);
    return result;
}

// 解析32位立即数
int parseImmediate32(const char* s, uint8_t* result) {
    char* copy = custom_strdup(s);
    trim(copy);
    
    // 保存原始的 errno
    int saved_errno = errno;
    errno = 0;
    
    unsigned long val = 0;
    int success = 1;
    
    if (strncmp(copy, "0x", 2) == 0) {
        val = strtoul(copy + 2, NULL, 16);
    } else if (strlen(copy) > 0 && 
               (copy[strlen(copy) - 1] == 'h' || copy[strlen(copy) - 1] == 'H')) {
        copy[strlen(copy) - 1] = '\0';
        val = strtoul(copy, NULL, 16);
    } else {
        val = strtoul(copy, NULL, 10);
    }
    
    // 检查是否转换失败
    if (errno == ERANGE) {
        success = 0;
    } else {
        result[0] = val & 0xFF;
        result[1] = (val >> 8) & 0xFF;
        result[2] = (val >> 16) & 0xFF;
        result[3] = (val >> 24) & 0xFF;
    }
    
    // 恢复 errno
    errno = saved_errno;
    free(copy);
    return success;
}

// 在符号表中查找
int findInSymTable(FirstPassData* data, const char* symbol, uint32_t* value) {
    for (size_t i = 0; i < data->symTableSize; i++) {
        if (strcmp(data->symTableKeys[i], symbol) == 0) {
            *value = data->symTableValues[i];
            return 1;
        }
    }
    return 0;
}

// 在常量表中查找
int findInConstTable(FirstPassData* data, const char* symbol, uint32_t* value) {
    for (size_t i = 0; i < data->constTableSize; i++) {
        if (strcmp(data->constTableKeys[i], symbol) == 0) {
            *value = data->constTableValues[i];
            return 1;
        }
    }
    return 0;
}

// 添加到符号表
void addToSymTable(FirstPassData* data, const char* key, uint32_t value) {
    uint32_t existingValue;
    if (findInSymTable(data, key, &existingValue)) {
        // 更新现有符号
        for (size_t i = 0; i < data->symTableSize; i++) {
            if (strcmp(data->symTableKeys[i], key) == 0) {
                data->symTableValues[i] = value;
                break;
            }
        }
    } else {
        // 添加新符号
        data->symTableSize++;
        data->symTableKeys = (char**)realloc(data->symTableKeys, data->symTableSize * sizeof(char*));
        data->symTableValues = (uint32_t*)realloc(data->symTableValues, data->symTableSize * sizeof(uint32_t));
        data->symTableKeys[data->symTableSize - 1] = custom_strdup(key);
        data->symTableValues[data->symTableSize - 1] = value;
    }
}

// 添加到常量表
void addToConstTable(FirstPassData* data, const char* key, uint32_t value) {
    data->constTableSize++;
    data->constTableKeys = (char**)realloc(data->constTableKeys, data->constTableSize * sizeof(char*));
    data->constTableValues = (uint32_t*)realloc(data->constTableValues, data->constTableSize * sizeof(uint32_t));
    data->constTableKeys[data->constTableSize - 1] = custom_strdup(key);
    data->constTableValues[data->constTableSize - 1] = value;
}

// 添加到数据标签
void addToDataLabels(FirstPassData* data, const char* key, uint32_t value) {
    data->dataLabelCount++;
    data->dataLabelKeys = (char**)realloc(data->dataLabelKeys, data->dataLabelCount * sizeof(char*));
    data->dataLabelValues = (uint32_t*)realloc(data->dataLabelValues, data->dataLabelCount * sizeof(uint32_t));
    data->dataLabelKeys[data->dataLabelCount - 1] = custom_strdup(key);
    data->dataLabelValues[data->dataLabelCount - 1] = value;
}

// 添加数据段内容
void addToDataSeg(FirstPassData* data, uint8_t* bytes, size_t size) {
    data->dataSegCount++;
    data->dataSeg = (uint8_t**)realloc(data->dataSeg, data->dataSegCount * sizeof(uint8_t*));
    data->dataSegSizes = (size_t*)realloc(data->dataSegSizes, data->dataSegCount * sizeof(size_t));
    data->dataSeg[data->dataSegCount - 1] = (uint8_t*)malloc(size);
    memcpy(data->dataSeg[data->dataSegCount - 1], bytes, size);
    data->dataSegSizes[data->dataSegCount - 1] = size;
}

// 解析 EQU 表达式
uint32_t parseEQUExpression(const char* expr, FirstPassData* data) {
    char* copy = custom_strdup(expr);
    trim(copy);
    
    // 检查是否是 $ - label 格式
    char* dollar = strstr(copy, "$");
    if (dollar) {
        char* minus = strstr(dollar, "-");
        if (minus) {
            // 格式: $ - label
            char* label = minus + 1;
            while (*label == ' ') label++;
            trim(label);
            
            // 查找标签地址
            for (size_t i = 0; i < data->dataLabelCount; i++) {
                if (strcmp(data->dataLabelKeys[i], label) == 0) {
                    uint32_t length = data->dataAddr - data->dataLabelValues[i];
                    free(copy);
                    return length;
                }
            }
        }
    }
    
    // 解析为立即数
    uint8_t imm[4];
    if (parseImmediate32(copy, imm)) {
        uint32_t result = imm[0] | (imm[1] << 8) | (imm[2] << 16) | (imm[3] << 24);
        free(copy);
        return result;
    }
    
    free(copy);
    return 0;
}

// 解析字符串数据
uint8_t* parseStringData(const char* str, size_t* size) {
    char* copy = custom_strdup(str);
    trim(copy);
    
    size_t len = strlen(copy);
    if (len < 2) {
        free(copy);
        return NULL;
    }
    
    // 检查是否被引号包围
    if ((copy[0] == '\'' && copy[len-1] == '\'') ||
        (copy[0] == '"' && copy[len-1] == '"')) {
        uint8_t* result = (uint8_t*)malloc(len - 1);
        memcpy(result, copy + 1, len - 2);
        result[len - 2] = '\0'; // 添加字符串结束符
        *size = len - 1; // 包含结束符
        free(copy);
        return result;
    }
    
    free(copy);
    return NULL;
}

// 解析 DD 数据
uint32_t parseDDValue(const char* str, FirstPassData* data) {
    char* copy = custom_strdup(str);
    trim(copy);
    
    // 尝试解析为数字
    uint8_t imm[4];
    if (parseImmediate32(copy, imm)) {
        uint32_t result = imm[0] | (imm[1] << 8) | (imm[2] << 16) | (imm[3] << 24);
        free(copy);
        return result;
    }
    
    // 尝试作为符号查找
    uint32_t value;
    if (findInSymTable(data, copy, &value)) {
        free(copy);
        return value;
    }
    
    free(copy);
    return 0;
}

// 完整的第一遍扫描实现
FirstPassData firstPassScan(char** lines, size_t lineCount) {
    FirstPassData data = {0};
    data.dataAddr = 0x2000;
    data.codeAddr = 0x1000;
    
    // 添加预定义符号
    addToSymTable(&data, "GetStdHandle", 0x00000000);
    addToSymTable(&data, "WriteConsoleA", 0x00000000);
    addToSymTable(&data, "ExitProcess", 0x00000000);
    
    char* currentSection = custom_strdup("text");
    
    for (size_t i = 0; i < lineCount; i++) {
        char* originalLine = custom_strdup(lines[i]);
        char* line = custom_strdup(lines[i]);
        trim(line);
        
        if (strlen(line) == 0) {
            free(originalLine);
            free(line);
            continue;
        }
        
        // 移除注释
        char* comment = strchr(line, ';');
        if (comment) {
            *comment = '\0';
            trim(line);
        }
        
        if (strlen(line) == 0) {
            free(originalLine);
            free(line);
            continue;
        }
        
        char* upperLine = custom_strdup(line);
        toUpper(upperLine);
        
        // 处理段定义
        if (strncmp(upperLine, "SECTION", 7) == 0) {
            int partCount;
            char** parts = splitString(upperLine, " \t", &partCount);
            if (partCount >= 2) {
                free(currentSection);
                currentSection = custom_strdup(parts[1]);
                // 移除点号（如果存在）
                if (currentSection[0] == '.') {
                    char* temp = currentSection;
                    currentSection = custom_strdup(temp + 1);
                    free(temp);
                }
                toLower(currentSection);
            }
            freeStringArray(parts, partCount);
            free(originalLine);
            free(line);
            free(upperLine);
            continue;
        }
        
        // 处理 GLOBAL 伪指令
        if (strncmp(upperLine, "GLOBAL", 6) == 0) {
            int partCount;
            char** parts = splitString(line, " \t", &partCount);
            for (int j = 1; j < partCount; j++) {
                data.globalSymsCount++;
                data.globalSyms = (char**)realloc(data.globalSyms, data.globalSymsCount * sizeof(char*));
                data.globalSyms[data.globalSymsCount - 1] = custom_strdup(parts[j]);
            }
            freeStringArray(parts, partCount);
            free(originalLine);
            free(line);
            free(upperLine);
            continue;
        }
        
        // 处理 EQU 伪指令
        char* equPos = strstr(upperLine, "EQU");
        if (equPos) {
            char* labelPart = (char*)malloc(equPos - upperLine + 1);
            strncpy(labelPart, line, equPos - upperLine);
            labelPart[equPos - upperLine] = '\0';
            trim(labelPart);
            
            char* valuePart = custom_strdup(line + (equPos - upperLine) + 3);
            trim(valuePart);
            
            // 移除标签末尾的冒号（如果有）
            if (labelPart[strlen(labelPart)-1] == ':') {
                labelPart[strlen(labelPart)-1] = '\0';
                trim(labelPart);
            }
            
            uint32_t value = parseEQUExpression(valuePart, &data);
            addToConstTable(&data, labelPart, value);
            
            free(labelPart);
            free(valuePart);
            free(originalLine);
            free(line);
            free(upperLine);
            continue;
        }
        
        // 处理标签
        char* colonPos = strchr(line, ':');
        if (colonPos && colonPos != line) { // 确保不是行首的冒号
            char* label = (char*)malloc(colonPos - line + 1);
            strncpy(label, line, colonPos - line);
            label[colonPos - line] = '\0';
            trim(label);
            
            if (strlen(label) > 0) {
                if (strcmp(currentSection, "text") == 0) {
                    addToSymTable(&data, label, data.codeAddr);
                } else if (strcmp(currentSection, "data") == 0) {
                    addToSymTable(&data, label, data.dataAddr);
                    addToDataLabels(&data, label, data.dataAddr);
                }
            }
            
            free(label);
            
            // 检查标签后是否有内容
            char* afterColon = colonPos + 1;
            trim(afterColon);
            if (strlen(afterColon) > 0) {
                // 标签和指令在同一行，重新处理剩余部分
                free(line);
                free(upperLine);
                line = custom_strdup(afterColon);
                upperLine = custom_strdup(afterColon);
                toUpper(upperLine);
            } else {
                free(originalLine);
                free(line);
                free(upperLine);
                continue;
            }
        }
        
        // 处理数据定义伪指令
        char* dbPos = strstr(upperLine, "DB");
        char* ddPos = strstr(upperLine, "DD");
        
        if (dbPos && strcmp(currentSection, "data") == 0) {
            // 处理 DB 伪指令
            char* labelPart = (char*)malloc(dbPos - upperLine + 1);
            strncpy(labelPart, line, dbPos - line);
            labelPart[dbPos - line] = '\0';
            trim(labelPart);
            
            char* dataPart = custom_strdup(line + (dbPos - line) + 2);
            trim(dataPart);
            
            // 如果有标签，添加到符号表
            if (strlen(labelPart) > 0) {
                if (labelPart[strlen(labelPart)-1] == ':') {
                    labelPart[strlen(labelPart)-1] = '\0';
                    trim(labelPart);
                }
                if (strlen(labelPart) > 0) {
                    addToSymTable(&data, labelPart, data.dataAddr);
                    addToDataLabels(&data, labelPart, data.dataAddr);
                }
            }
            
            // 解析数据
            size_t dataSize;
            uint8_t* parsedData;
            
            // 检查是否是字符串
            parsedData = parseStringData(dataPart, &dataSize);
            if (parsedData) {
                addToDataSeg(&data, parsedData, dataSize);
                data.dataAddr += dataSize;
                free(parsedData);
            } else {
                // 作为单个字节处理
                uint8_t byte = parseImmediate(dataPart);
                addToDataSeg(&data, &byte, 1);
                data.dataAddr += 1;
            }
            
            free(labelPart);
            free(dataPart);
            free(originalLine);
            free(line);
            free(upperLine);
            continue;
        }
        
        if (ddPos && strcmp(currentSection, "data") == 0) {
            // 处理 DD 伪指令
            char* labelPart = (char*)malloc(ddPos - upperLine + 1);
            strncpy(labelPart, line, ddPos - line);
            labelPart[ddPos - line] = '\0';
            trim(labelPart);
            
            char* dataPart = custom_strdup(line + (ddPos - line) + 2);
            trim(dataPart);
            
            // 如果有标签，添加到符号表
            if (strlen(labelPart) > 0) {
                if (labelPart[strlen(labelPart)-1] == ':') {
                    labelPart[strlen(labelPart)-1] = '\0';
                    trim(labelPart);
                }
                if (strlen(labelPart) > 0) {
                    addToSymTable(&data, labelPart, data.dataAddr);
                    addToDataLabels(&data, labelPart, data.dataAddr);
                }
            }
            
            // 解析32位数据
            uint32_t ddValue = parseDDValue(dataPart, &data);
            uint8_t ddBytes[4];
            ddBytes[0] = ddValue & 0xFF;
            ddBytes[1] = (ddValue >> 8) & 0xFF;
            ddBytes[2] = (ddValue >> 16) & 0xFF;
            ddBytes[3] = (ddValue >> 24) & 0xFF;
            
            addToDataSeg(&data, ddBytes, 4);
            data.dataAddr += 4;
            
            free(labelPart);
            free(dataPart);
            free(originalLine);
            free(line);
            free(upperLine);
            continue;
        }
        
        // 收集代码行并计算地址（只在text段）
        if (strcmp(currentSection, "text") == 0) {
            data.codeLinesCount++;
            data.codeLines = (char**)realloc(data.codeLines, data.codeLinesCount * sizeof(char*));
            data.codeLines[data.codeLinesCount - 1] = custom_strdup(originalLine);
            
            // 计算指令大小
            int fieldCount;
            char** fields = splitString(upperLine, " \t", &fieldCount);
            if (fieldCount > 0) {
                data.codeAddr += calculateInstructionSize(fields, fieldCount);
            }
            freeStringArray(fields, fieldCount);
        }
        
        free(originalLine);
        free(line);
        free(upperLine);
    }
    
    free(currentSection);
    return data;
}

// 解析立即数或符号（32位）
int parseImmediateOrSymbol32(const char* s, FirstPassData* firstPass, uint8_t* result) {
    // 先检查常量表
    uint32_t constValue;
    if (findInConstTable(firstPass, s, &constValue)) {
        result[0] = constValue & 0xFF;
        result[1] = (constValue >> 8) & 0xFF;
        result[2] = (constValue >> 16) & 0xFF;
        result[3] = (constValue >> 24) & 0xFF;
        return 1;
    }
    
    // 再检查符号表
    uint32_t symValue;
    if (findInSymTable(firstPass, s, &symValue)) {
        result[0] = symValue & 0xFF;
        result[1] = (symValue >> 8) & 0xFF;
        result[2] = (symValue >> 16) & 0xFF;
        result[3] = (symValue >> 24) & 0xFF;
        return 1;
    }
    
    // 最后解析为立即数
    return parseImmediate32(s, result);
}

// 汇编指令解析
int assembleInstruction(const char* line, uint32_t address, 
                        FirstPassData* firstPass, 
                        uint8_t* code, int* codeSize) {
    // 复制并处理行
    char* lineCopy = custom_strdup(line);
    
    // 替换逗号
    for (int i = 0; lineCopy[i]; i++) {
        if (lineCopy[i] == ',') lineCopy[i] = ' ';
    }
    
    // 分割字段
    int fieldCount;
    char** fields = splitString(lineCopy, " ", &fieldCount);
    if (fieldCount == 0) {
        free(lineCopy);
        freeStringArray(fields, fieldCount);
        return 0;
    }
    
    char* mnemonic = fields[0];
    toUpper(mnemonic);
    
    // 跳过伪指令
    if (strcmp(mnemonic, "SECTION") == 0 || strcmp(mnemonic, "GLOBAL") == 0 ||
        strstr(mnemonic, "EQU") != NULL || strstr(mnemonic, "DB") != NULL ||
        strstr(mnemonic, "DD") != NULL) {
        free(lineCopy);
        freeStringArray(fields, fieldCount);
        *codeSize = 0;
        return 1;
    }
    
    int success = 1;
    
    if (strcmp(mnemonic, "PUSH") == 0) {
        if (fieldCount < 2) {
            success = 0;
        } else {
            char* src = fields[1];
            toUpper(src);
            
            // 处理32位寄存器压栈
            if (src[0] == 'E') {
                uint8_t regCode = getRegisterValue(src);
                if (regCode == 0 && strcmp(src, "EAX") != 0) {
                    success = 0;
                } else {
                    code[0] = 0x50 + regCode;
                    *codeSize = 1;
                }
            } else {
                // 处理立即数压栈
                uint8_t imm32[4];
                if (parseImmediateOrSymbol32(src, firstPass, imm32)) {
                    code[0] = 0x68;
                    memcpy(code + 1, imm32, 4);
                    *codeSize = 5;
                } else {
                    success = 0;
                }
            }
        }
    } else if (strcmp(mnemonic, "MOV") == 0) {
        if (fieldCount < 3) {
            success = 0;
        } else {
            char* dst = fields[1];
            char* src = fields[2];
            toUpper(dst);
            toUpper(src);
            
            if (dst[0] == 'E' && src[0] == 'E') {
                uint8_t dstCode = getRegisterValue(dst);
                uint8_t srcCode = getRegisterValue(src);
                
                if (dstCode == 0 && strcmp(dst, "EAX") != 0) {
                    success = 0;
                } else if (srcCode == 0 && strcmp(src, "EAX") != 0) {
                    success = 0;
                } else {
                    uint8_t modrm = 0xC0 | (srcCode << 3) | dstCode;
                    code[0] = 0x8B;
                    code[1] = modrm;
                    *codeSize = 2;
                }
            } else if (dst[0] == 'E') {
                uint8_t regCode = getRegisterValue(dst);
                if (regCode == 0 && strcmp(dst, "EAX") != 0) {
                    success = 0;
                } else {
                    // 检查源操作数
                    uint8_t imm32[4];
                    if (parseImmediateOrSymbol32(src, firstPass, imm32)) {
                        code[0] = 0xB8 + regCode;
                        memcpy(code + 1, imm32, 4);
                        *codeSize = 5;
                    } else {
                        success = 0;
                    }
                }
            } else {
                uint8_t regCode = getRegisterValue(dst);
                if (regCode == 0 && strcmp(dst, "AL") != 0) {
                    success = 0;
                } else {
                    uint8_t imm = parseImmediate(src);
                    code[0] = 0xB0 + regCode;
                    code[1] = imm;
                    *codeSize = 2;
                }
            }
        }
    } else if (strcmp(mnemonic, "CALL") == 0) {
        if (fieldCount < 2) {
            success = 0;
        } else {
            char* funcName = fields[1];
            
            // 从符号表获取函数地址
            uint32_t addr;
            if (findInSymTable(firstPass, funcName, &addr)) {
                // 计算相对偏移
                int32_t offset = (int32_t)addr - (int32_t)address - 5;
                
                code[0] = 0xE8;
                code[1] = offset & 0xFF;
                code[2] = (offset >> 8) & 0xFF;
                code[3] = (offset >> 16) & 0xFF;
                code[4] = (offset >> 24) & 0xFF;
                *codeSize = 5;
            } else {
                success = 0;
            }
        }
    } else if (strcmp(mnemonic, "INT") == 0) {
        if (fieldCount < 2) {
            success = 0;
        } else {
            uint8_t imm = parseImmediate(fields[1]);
            code[0] = 0xCD;
            code[1] = imm;
            *codeSize = 2;
        }
    } else if (strcmp(mnemonic, "XOR") == 0) {
        if (fieldCount < 3) {
            success = 0;
        } else {
            char* dst = fields[1];
            char* src = fields[2];
            toUpper(dst);
            toUpper(src);
            
            if (strcmp(dst, src) == 0 && dst[0] == 'E') {
                uint8_t regCode = getRegisterValue(dst);
                if (regCode == 0 && strcmp(dst, "EAX") != 0) {
                    success = 0;
                } else {
                    code[0] = 0x31;
                    code[1] = 0xC0 + (regCode * 9);
                    *codeSize = 2;
                }
            } else {
                success = 0;
            }
        }
    } else if (strcmp(mnemonic, "RET") == 0) {
        code[0] = 0xC3;
        *codeSize = 1;
    } else if (strcmp(mnemonic, "NOP") == 0) {
        code[0] = 0x90;
        *codeSize = 1;
    } else {
        success = 0;
    }
    
    free(lineCopy);
    freeStringArray(fields, fieldCount);
    return success;
}

// 完整的 assembleFile 函数
AssemblyResult assembleFile(const char* inputFile, const char* format, int verbose, int generateListing) {
    AssemblyResult result = {0};
    
    // 读取源文件
    size_t lineCount;
    char** lines = readSourceFile(inputFile, &lineCount);
    if (!lines) {
        result.error = 1;
        result.errorMsg = custom_strdup("Failed to read source file");
        return result;
    }
    
    // 第一遍扫描
    FirstPassData firstPass = firstPassScan(lines, lineCount);
    
    // 第二遍扫描：生成机器码
    uint8_t* machineCode = (uint8_t*)malloc(1024);
    size_t machineCodeSize = 0;
    size_t machineCodeCapacity = 1024;
    
    uint32_t codeAddress = 0x1000;
    
    for (size_t i = 0; i < firstPass.codeLinesCount; i++) {
        char* line = custom_strdup(firstPass.codeLines[i]);
        trim(line);
        
        if (strlen(line) == 0) {
            free(line);
            continue;
        }
        
        // 移除注释
        char* comment = strchr(line, ';');
        if (comment) {
            *comment = '\0';
            trim(line);
        }
        
        if (strlen(line) == 0) {
            free(line);
            continue;
        }
        
        // 跳过伪指令
        char* upperLine = custom_strdup(line);
        toUpper(upperLine);
        
        if (strncmp(upperLine, "SECTION", 7) == 0 ||
            strncmp(upperLine, "GLOBAL", 6) == 0 ||
            strstr(upperLine, "EQU") != NULL ||
            strstr(upperLine, "DB") != NULL ||
            strstr(upperLine, "DD") != NULL) {
            free(line);
            free(upperLine);
            continue;
        }
        
        free(upperLine);
        
        // 处理标签
        char* colonPos = strchr(line, ':');
        if (colonPos && colonPos != line + strlen(line) - 1) {
            // 标签和指令在同一行
            char* afterColon = colonPos + 1;
            trim(afterColon);
            
            if (strlen(afterColon) == 0) {
                free(line);
                continue;
            }
            
            // 只处理冒号后的部分
            free(line);
            line = custom_strdup(afterColon);
        } else if (line[strlen(line)-1] == ':') {
            // 只有标签的行
            free(line);
            continue;
        }
        
        // 汇编指令
        uint8_t codeBuffer[16];
        int codeSize;
        
        if (assembleInstruction(line, codeAddress, &firstPass, codeBuffer, &codeSize)) {
            // 检查是否需要扩容
            if (machineCodeSize + codeSize > machineCodeCapacity) {
                machineCodeCapacity *= 2;
                machineCode = (uint8_t*)realloc(machineCode, machineCodeCapacity);
            }
            
            memcpy(machineCode + machineCodeSize, codeBuffer, codeSize);
            machineCodeSize += codeSize;
            
            // 生成清单
            if (generateListing || verbose) {
                char hexStr[128];
                snprintf(hexStr, sizeof(hexStr), "%08X: ", codeAddress);
                char* ptr = hexStr + strlen(hexStr);
                
                for (int j = 0; j < codeSize; j++) {
                    snprintf(ptr, 4, "%02X ", codeBuffer[j]);
                    ptr += 3;
                }
                
                for (int j = codeSize; j < 8; j++) {
                    ptr[0] = ' '; ptr[1] = ' '; ptr[2] = ' ';
                    ptr += 3;
                }
                
                char listingLine[256];
                snprintf(listingLine, sizeof(listingLine), "%-30s ; %s", hexStr, firstPass.codeLines[i]);
                
                result.listingCount++;
                result.listing = (char**)realloc(result.listing, result.listingCount * sizeof(char*));
                result.listing[result.listingCount - 1] = custom_strdup(listingLine);
            }
            
            codeAddress += codeSize;
        } else {
            // 汇编失败
            result.error = 1;
            char errorMsg[256];
            snprintf(errorMsg, sizeof(errorMsg), "Assembly failed at line: %s", firstPass.codeLines[i]);
            result.errorMsg = custom_strdup(errorMsg);
            break;
        }
        
        free(line);
    }
    
    // 设置结果
    if (!result.error) {
        result.machineCode = machineCode;
        result.machineCodeSize = machineCodeSize;
        
        // 合并数据段
        result.dataBytesSize = 0;
        for (size_t i = 0; i < firstPass.dataSegCount; i++) {
            result.dataBytesSize += firstPass.dataSegSizes[i];
        }
        
        if (result.dataBytesSize > 0) {
            result.dataBytes = (uint8_t*)malloc(result.dataBytesSize);
            size_t offset = 0;
            for (size_t i = 0; i < firstPass.dataSegCount; i++) {
                memcpy(result.dataBytes + offset, firstPass.dataSeg[i], firstPass.dataSegSizes[i]);
                offset += firstPass.dataSegSizes[i];
            }
        } else {
            result.dataBytes = (uint8_t*)malloc(1);
            result.dataBytesSize = 0;
        }
    } else {
        free(machineCode);
    }
    
    // 清理
    for (size_t i = 0; i < lineCount; i++) {
        free(lines[i]);
    }
    free(lines);
    
    freeFirstPassData(&firstPass);
    
    return result;
}

// 清理 FirstPassData
void freeFirstPassData(FirstPassData* data) {
    if (data->symTableKeys) {
        for (size_t i = 0; i < data->symTableSize; i++) {
            free(data->symTableKeys[i]);
        }
        free(data->symTableKeys);
    }
    if (data->symTableValues) free(data->symTableValues);
    
    if (data->constTableKeys) {
        for (size_t i = 0; i < data->constTableSize; i++) {
            free(data->constTableKeys[i]);
        }
        free(data->constTableKeys);
    }
    if (data->constTableValues) free(data->constTableValues);
    
    if (data->dataSeg) {
        for (size_t i = 0; i < data->dataSegCount; i++) {
            free(data->dataSeg[i]);
        }
        free(data->dataSeg);
    }
    if (data->dataSegSizes) free(data->dataSegSizes);
    
    if (data->codeLines) {
        for (size_t i = 0; i < data->codeLinesCount; i++) {
            free(data->codeLines[i]);
        }
        free(data->codeLines);
    }
    
    if (data->dataLabelKeys) {
        for (size_t i = 0; i < data->dataLabelCount; i++) {
            free(data->dataLabelKeys[i]);
        }
        free(data->dataLabelKeys);
    }
    if (data->dataLabelValues) free(data->dataLabelValues);
    
    if (data->globalSyms) {
        for (size_t i = 0; i < data->globalSymsCount; i++) {
            free(data->globalSyms[i]);
        }
        free(data->globalSyms);
    }
}

// 写入 COFF 格式文件
int writeCOFFFile(const char* filename, uint8_t* code, size_t codeSize, 
                  uint8_t* data, size_t dataSize) {
    FILE* file = fopen(filename, "wb");
    if (!file) {
        return 1;
    }
    
    COFFHeader header;
    memset(&header, 0, sizeof(header));
    header.Machine = 0x014C;
    header.NumberOfSections = 2;
    header.TimeDateStamp = (uint32_t)time(NULL);
    header.PointerToSymbolTable = 0;
    header.NumberOfSymbols = 0;
    header.SizeOfOptionalHeader = 0;
    header.Characteristics = 0x010F;
    
    fwrite(&header, sizeof(header), 1, file);
    
    SectionHeader textSection;
    memset(&textSection, 0, sizeof(textSection));
    memcpy(textSection.Name, ".text", 5);
    textSection.VirtualSize = codeSize;
    textSection.VirtualAddress = 0x1000;
    textSection.SizeOfRawData = codeSize;
    textSection.PointerToRawData = sizeof(COFFHeader) + 2 * sizeof(SectionHeader);
    textSection.PointerToRelocations = 0;
    textSection.PointerToLineNumbers = 0;
    textSection.NumberOfRelocations = 0;
    textSection.NumberOfLineNumbers = 0;
    textSection.Characteristics = 0x60000020;
    
    fwrite(&textSection, sizeof(textSection), 1, file);
    
    SectionHeader dataSection;
    memset(&dataSection, 0, sizeof(dataSection));
    memcpy(dataSection.Name, ".data", 5);
    dataSection.VirtualSize = dataSize;
    dataSection.VirtualAddress = 0x2000;
    dataSection.SizeOfRawData = dataSize;
    dataSection.PointerToRawData = sizeof(COFFHeader) + 2 * sizeof(SectionHeader) + codeSize;
    dataSection.PointerToRelocations = 0;
    dataSection.PointerToLineNumbers = 0;
    dataSection.NumberOfRelocations = 0;
    dataSection.NumberOfLineNumbers = 0;
    dataSection.Characteristics = 0xC0000040;
    
    fwrite(&dataSection, sizeof(dataSection), 1, file);
    
    // 写入代码和数据
    fwrite(code, 1, codeSize, file);
    fwrite(data, 1, dataSize, file);
    
    fclose(file);
    return 0;
}

// 写入原始二进制文件
int writeRawFile(const char* filename, uint8_t* data, size_t dataSize) {
    FILE* file = fopen(filename, "wb");
    if (!file) {
        return 1;
    }
    
    fwrite(data, 1, dataSize, file);
    fclose(file);
    return 0;
}

// 生成汇编清单文件
int writeListingFile(const char* filename, char** lines, size_t lineCount) {
    FILE* file = fopen(filename, "w");
    if (!file) {
        return 1;
    }
    
    fprintf(file, "LASM Assembly Listing\n");
    fprintf(file, "=======================\n");
    fprintf(file, "Address   Machine Code   Source\n");
    fprintf(file, "----------------------------------------\n");
    
    for (size_t i = 0; i < lineCount; i++) {
        fprintf(file, "%s\n", lines[i]);
    }
    
    fclose(file);
    return 0;
}

// 清理 AssemblyResult
void freeAssemblyResult(AssemblyResult* result) {
    if (result->machineCode) free(result->machineCode);
    if (result->dataBytes) free(result->dataBytes);
    if (result->listing) {
        for (size_t i = 0; i < result->listingCount; i++) {
            free(result->listing[i]);
        }
        free(result->listing);
    }
    if (result->errorMsg) free(result->errorMsg);
}

// 主函数
int main(int argc, char* argv[]) {
    Config config = {0};
    config.outputDir = custom_strdup(".");
    config.format = custom_strdup("coff");
    config.parallel = 4;
    config.inputFiles = NULL;
    config.inputCount = 0;
    
    // 解析命令行参数
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            config.outputFile = custom_strdup(argv[++i]);
        } else if (strcmp(argv[i], "-dir") == 0 && i + 1 < argc) {
            free(config.outputDir);
            config.outputDir = custom_strdup(argv[++i]);
        } else if (strcmp(argv[i], "-f") == 0 && i + 1 < argc) {
            free(config.format);
            config.format = custom_strdup(argv[++i]);
        } else if (strcmp(argv[i], "-v") == 0) {
            config.verbose = 1;
        } else if (strcmp(argv[i], "-h") == 0) {
            config.help = 1;
        } else if (strcmp(argv[i], "-l") == 0) {
            config.list = 1;
        } else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            config.parallel = atoi(argv[++i]);
        } else if (argv[i][0] != '-') {
            // 输入文件
            config.inputCount++;
            config.inputFiles = (char**)realloc(config.inputFiles, config.inputCount * sizeof(char*));
            config.inputFiles[config.inputCount - 1] = custom_strdup(argv[i]);
        } else {
            printf("Unknown option: %s\n", argv[i]);
            printf("Usage: lasm [options] <input1.asm> [input2.asm...]\n");
            printf("Options:\n");
            printf("  -o <file>      Output file name (overrides default)\n");
            printf("  -dir <path>    Output directory (default: .)\n");
            printf("  -f <format>    Output format: raw, coff (default: coff)\n");
            printf("  -v             Verbose output\n");
            printf("  -l             Generate listing file\n");
            printf("  -p <num>       Parallel goroutines (default: 4)\n");
            printf("  -h             Show help\n");
            return 1;
        }
    }
    
    // 帮助和输入检查
    if (config.help || config.inputCount == 0) {
        printf("LASM Assembler v2.0 (修复寄存器间MOV指令)\n");
        printf("Usage: lasm [options] <input1.asm> [input2.asm...]\n\n");
        printf("Options:\n");
        printf("  -o <file>      Output file name (overrides default)\n");
        printf("  -dir <path>    Output directory (default: .)\n");
        printf("  -f <format>    Output format: raw, coff (default: coff)\n");
        printf("  -v             Verbose output\n");
        printf("  -l             Generate listing file\n");
        printf("  -p <num>       Parallel goroutines (default: 4)\n");
        printf("  -h             Show help\n");
        return 0;
    }
    
    // 检查文件是否存在
    for (int i = 0; i < config.inputCount; i++) {
        if (!fileExists(config.inputFiles[i])) {
            printf("Error: File not found - %s\n", config.inputFiles[i]);
            return 1;
        }
    }
    
    if (config.outputFile != NULL && config.inputCount > 1) {
        printf("Error: -o can only be used with a single input file\n");
        return 1;
    }
    
    if (config.verbose) {
        printf("LASM Assembler v2.0\n");
        printf("Input files: %d\n", config.inputCount);
        if (config.outputFile != NULL) {
            printf("Output file: %s\n", config.outputFile);
        } else {
            printf("Output dir: %s (%s format)\n", config.outputDir, config.format);
        }
        printf("----------------------------\n");
    }
    
    // 创建输出目录
#ifdef _WIN32
    _mkdir(config.outputDir);
#else
    mkdir(config.outputDir, 0755);
#endif
    
    // 计时开始
    clock_t startTime = clock();
    
    // 处理每个文件
    for (int i = 0; i < config.inputCount; i++) {
        char* inputFile = config.inputFiles[i];
        
        // 确定输出文件名
        char outputFile[1024];
        if (config.outputFile != NULL) {
            strcpy(outputFile, config.outputFile);
        } else {
            char* baseName = strrchr(inputFile, '/');
            if (baseName == NULL) baseName = strrchr(inputFile, '\\');
            if (baseName == NULL) baseName = inputFile;
            else baseName++;
            
            char tempName[256];
            strcpy(tempName, baseName);
            
            char* dot = strrchr(tempName, '.');
            if (dot != NULL) *dot = '\0';
            
            const char* ext = strcmp(config.format, "coff") == 0 ? "obj" : "bin";
            snprintf(outputFile, sizeof(outputFile), "%s/%s.%s", config.outputDir, tempName, ext);
        }
        
        if (config.verbose) {
            printf("Processing: %s -> %s\n", inputFile, outputFile);
        }
        
        // 汇编文件
        AssemblyResult result = assembleFile(inputFile, config.format, config.verbose, config.list);
        if (result.error) {
            printf("Error processing %s: %s\n", inputFile, result.errorMsg);
            freeAssemblyResult(&result);
            continue;
        }
        
        // 写入输出文件
        int writeResult;
        if (strcmp(config.format, "coff") == 0) {
            writeResult = writeCOFFFile(outputFile, result.machineCode, result.machineCodeSize,
                                       result.dataBytes, result.dataBytesSize);
        } else {
            // 合并代码和数据
            uint8_t* allData = (uint8_t*)malloc(result.machineCodeSize + result.dataBytesSize);
            memcpy(allData, result.machineCode, result.machineCodeSize);
            memcpy(allData + result.machineCodeSize, result.dataBytes, result.dataBytesSize);
            
            writeResult = writeRawFile(outputFile, allData, result.machineCodeSize + result.dataBytesSize);
            free(allData);
        }
        
        if (writeResult != 0) {
            printf("Write failed for %s\n", outputFile);
            freeAssemblyResult(&result);
            continue;
        }
        
        // 生成清单文件
        if (config.list && result.listingCount > 0) {
            char listFile[1024];
            if (config.outputFile != NULL) {
                char* dot = strrchr(config.outputFile, '.');
                if (dot != NULL) {
                    size_t len = dot - config.outputFile;
                    strncpy(listFile, config.outputFile, len);
                    listFile[len] = '\0';
                    strcat(listFile, ".lst");
                } else {
                    snprintf(listFile, sizeof(listFile), "%s.lst", config.outputFile);
                }
            } else {
                char* baseName = strrchr(inputFile, '/');
                if (baseName == NULL) baseName = strrchr(inputFile, '\\');
                if (baseName == NULL) baseName = inputFile;
                else baseName++;
                
                char tempName[256];
                strcpy(tempName, baseName);
                
                char* dot = strrchr(tempName, '.');
                if (dot != NULL) *dot = '\0';
                
                snprintf(listFile, sizeof(listFile), "%s/%s.lst", config.outputDir, tempName);
            }
            
            if (writeListingFile(listFile, result.listing, result.listingCount) != 0) {
                printf("Listing write failed for %s\n", listFile);
            }
        }
        
        if (config.verbose) {
            printf("Completed: %s (code: %zu bytes, data: %zu bytes)\n",
                   inputFile, result.machineCodeSize, result.dataBytesSize);
        }
        
        freeAssemblyResult(&result);
    }
    
    // 计时结束
    clock_t endTime = clock();
    double duration = (double)(endTime - startTime) / CLOCKS_PER_SEC;
    
    if (config.verbose) {
        printf("----------------------------\n");
        printf("All files processed in %.3f seconds\n", duration);
    }
    
    // 清理
    free(config.outputFile);
    free(config.outputDir);
    free(config.format);
    for (int i = 0; i < config.inputCount; i++) {
        free(config.inputFiles[i]);
    }
    free(config.inputFiles);
    
    return 0;
}