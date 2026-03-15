#ifndef DATATYPE_H
#define DATATYPE_H

#include <string>

// 数据类型定义
enum class DataType {
    INT, STRING, FLOAT, BOOL, VOID, UNKNOWN
};

// 类型转换工具函数
DataType tokenTypeToDataType(const std::string& typeStr);
std::string dataTypeToString(DataType type);

#endif // DATATYPE_H
