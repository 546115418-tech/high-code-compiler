// src/elf_loader.cpp
#include "linker.h"
#include "elf.h"

bool SimpleLinker::loadELFFile(std::ifstream& file, const std::string& filename, 
                               std::streamsize fileSize) {
    if (verbose) std::cout << "  Loading as ELF..." << std::endl;
    
    Elf32_Ehdr ehdr;
    file.seekg(0, std::ios::beg);
    file.read((char*)&ehdr, sizeof(ehdr));
    
    if (verbose) {
        std::cout << "  ELF Format: " << ehdr.e_shnum << " sections, "
                  << "machine: 0x" << std::hex << ehdr.e_machine << std::dec << std::endl;
    }
    
    std::vector<Elf32_Shdr> shdrs(ehdr.e_shnum);
    file.seekg(ehdr.e_shoff);
    file.read((char*)shdrs.data(), sizeof(Elf32_Shdr) * ehdr.e_shnum);
    
    Elf32_Shdr& shstr_shdr = shdrs[ehdr.e_shstrndx];
    std::vector<char> shstrtab(shstr_shdr.sh_size);
    file.seekg(shstr_shdr.sh_offset);
    file.read(shstrtab.data(), shstrtab.size());
    
    std::map<int, std::vector<uint8_t>> section_data;
    std::map<int, std::vector<Elf32_Rel>> section_relocs;
    
    for (int i = 0; i < ehdr.e_shnum; i++) {
        Elf32_Shdr& shdr = shdrs[i];
        if (shdr.sh_type != SHT_NOBITS && shdr.sh_size > 0) {
            std::vector<uint8_t> data(shdr.sh_size);
            file.seekg(shdr.sh_offset);
            file.read((char*)data.data(), data.size());
            section_data[i] = std::move(data);
        }
    }
    
    // 解析符号表
    for (int i = 0; i < ehdr.e_shnum; i++) {
        Elf32_Shdr& shdr = shdrs[i];
        if (shdr.sh_type == SHT_SYMTAB) {
            int num_syms = shdr.sh_size / sizeof(Elf32_Sym);
            Elf32_Sym* syms = (Elf32_Sym*)section_data[i].data();
            
            Elf32_Shdr& str_shdr = shdrs[shdr.sh_link];
            char* strtab = (char*)section_data[shdr.sh_link].data();
            
            for (int j = 0; j < num_syms; j++) {
                Elf32_Sym& sym = syms[j];
                std::string sym_name;
                if (sym.st_name > 0) {
                    sym_name = std::string(strtab + sym.st_name);
                }
                
                if (ELF32_ST_BIND(sym.st_info) == STB_GLOBAL && !sym_name.empty()) {
                    SymbolInfo info;
                    info.name = sym_name;
                    info.filename = filename;
                    info.value = sym.st_value;
                    info.section = sym.st_shndx;
                    info.size = sym.st_size;
                    info.defined = (sym.st_shndx != 0 && sym.st_shndx < 0xFF00);
                    info.external = true;
                    
                    allSymbols[filename].push_back(info);
                    
                    if (info.defined) {
                        globalSymbols[sym_name] = info;
                    }
                    
                    symbolIndexToName[j] = sym_name;
                }
            }
        }
    }
    
    // 解析重定位节
    for (int i = 0; i < ehdr.e_shnum; i++) {
        Elf32_Shdr& shdr = shdrs[i];
        if (shdr.sh_type == SHT_REL) {
            int num_rel = shdr.sh_size / sizeof(Elf32_Rel);
            Elf32_Rel* rels = (Elf32_Rel*)section_data[i].data();
            
            int target_section = shdr.sh_info;
            section_relocs[target_section].assign(rels, rels + num_rel);
        }
    }
    
    // 处理每个节
    for (int i = 0; i < ehdr.e_shnum; i++) {
        Elf32_Shdr& shdr = shdrs[i];
        const char* name = &shstrtab[shdr.sh_name];
        std::string sec_name = name;
        
        if (sec_name.empty() || 
            sec_name == ".shstrtab" ||
            sec_name == ".symtab" ||
            sec_name == ".strtab" ||
            shdr.sh_type == SHT_SYMTAB ||
            shdr.sh_type == SHT_STRTAB ||
            shdr.sh_type == SHT_REL) {
            continue;
        }
        
        SectionInfo sec;
        sec.filename = filename;
        sec.name = sec_name;
        sec.originalAddress = shdr.sh_addr;
        sec.originalIndex = i;
        sec.globalIndex = sections.size();
        sec.characteristics = shdr.sh_flags;
        
        sec.isCode = (shdr.sh_flags & SHF_EXECINSTR) != 0;
        sec.isData = (shdr.sh_flags & SHF_ALLOC) != 0 && !sec.isCode;
        sec.isBSS = (shdr.sh_type == SHT_NOBITS);
        
        if (!sec.isBSS && section_data.count(i)) {
            sec.data = std::move(section_data[i]);
        }
        
        if (section_relocs.count(i)) {
            for (const auto& rel : section_relocs[i]) {
                uint32_t sym_idx = ELF32_R_SYM(rel.r_info);
                uint16_t rel_type = ELF32_R_TYPE(rel.r_info);
                
                sec.relocations.push_back({rel.r_offset, sym_idx});
                sec.relocTypes.push_back({rel.r_offset, rel_type});
                totalRelocations++;
            }
        }
        
        sections.push_back(sec);
        
        if (verbose) {
            std::cout << "  Section [" << std::setw(2) << i << "]: " << sec_name;
            std::cout << " (" << sec.data.size() << " bytes)";
            if (sec.isCode) std::cout << " [CODE]";
            if (sec.isData) std::cout << " [DATA]";
            if (sec.isBSS) std::cout << " [BSS]";
            if (!sec.relocations.empty()) std::cout << " [" << sec.relocations.size() << " relocs]";
            std::cout << std::endl;
        }
    }
    
    return true;
}