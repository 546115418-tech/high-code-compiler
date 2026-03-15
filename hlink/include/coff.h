// include/coff.h
#ifndef HLINK_COFF_H
#define HLINK_COFF_H

#include <cstdint>

#pragma pack(push, 1)

struct COFF_FileHeader {
    uint16_t Machine;
    uint16_t NumberOfSections;
    uint32_t TimeDateStamp;
    uint32_t PointerToSymbolTable;
    uint32_t NumberOfSymbols;
    uint16_t SizeOfOptionalHeader;
    uint16_t Characteristics;
};

struct COFF_SectionHeader {
    char Name[8];
    uint32_t VirtualSize;
    uint32_t VirtualAddress;
    uint32_t SizeOfRawData;
    uint32_t PointerToRawData;
    uint32_t PointerToRelocations;
    uint32_t PointerToLinenumbers;
    uint16_t NumberOfRelocations;
    uint16_t NumberOfLinenumbers;
    uint32_t Characteristics;
};

struct COFF_Symbol {
    union {
        char ShortName[8];
        struct {
            uint32_t Zeroes;
            uint32_t Offset;
        } LongName;
    };
    uint32_t Value;
    int16_t SectionNumber;
    uint16_t Type;
    uint8_t StorageClass;
    uint8_t NumberOfAuxSymbols;
};

struct COFF_Relocation {
    uint32_t VirtualAddress;
    uint32_t SymbolTableIndex;
    uint16_t Type;
};

#pragma pack(pop)

// 重定位类型常量
#define RELOC_ABS32  0x0006  // x86 绝对32位
#define RELOC_REL32  0x0014  // x86 相对32位 (call/jmp)
#define RELOC_ARM32  0x0002  // ARM 绝对32位
#define RELOC_THMCALL 0x000A // ARM Thumb 调用

#endif // HLINK_COFF_H