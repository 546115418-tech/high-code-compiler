#include "datatype.h"

DataType tokenTypeToDataType(const std::string& typeStr) {
    if (typeStr == "<int>") return DataType::INT;
    if (typeStr == "<string>") return DataType::STRING;
    if (typeStr == "<float>") return DataType::FLOAT;
    if (typeStr == "<bool>") return DataType::BOOL;
    return DataType::UNKNOWN;
}

std::string dataTypeToString(DataType type) {
    switch (type) {
        case DataType::INT: return "int";
        case DataType::STRING: return "string";
        case DataType::FLOAT: return "float";
        case DataType::BOOL: return "bool";
        case DataType::VOID: return "void";
        default: return "unknown";
    }
}
