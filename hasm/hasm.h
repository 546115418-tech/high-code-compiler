// include/assembler.h
#ifndef HLINK_ASSEMBLER_H
#define HLINK_ASSEMBLER_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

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

// 汇编结果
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

// 函数声明
char** readSourceFile(const char* filename, size_t* lineCount);
FirstPassData firstPassScan(char** lines, size_t lineCount);
AssemblyResult assembleFile(const char* inputFile, const char* format, int verbose, int generateListing);
void freeFirstPassData(FirstPassData* data);
void freeAssemblyResult(AssemblyResult* result);

// 输出函数
int writeCOFFFile(const char* filename, uint8_t* code, size_t codeSize, 
                  uint8_t* data, size_t dataSize);
int writeRawFile(const char* filename, uint8_t* data, size_t dataSize);
int writeListingFile(const char* filename, char** lines, size_t lineCount);

#ifdef __cplusplus
}
#endif

#endif // HLINK_ASSEMBLER_H