#ifndef RESULT_H
#define RESULT_H

#include <stdint.h>
#include <stddef.h>

/**
 * @brief 通用函数执行结果枚举
 */
typedef enum
{
    RESULT_OK,          // 执行成功
    RESULT_NULL,        // 空指针错误，传入的指针为 NULL
    RESULT_RANGE,       // 参数超出允许范围
    RESULT_STATE,       // 状态错误，当前状态不允许执行该操作
    RESULT_BUSY,        // 资源忙，暂时无法执行该操作
    RESULT_NO_DATA,     // 暂无可用数据
    RESULT_NO_MEMORY,   // 内存不足，内存分配失败
    RESULT_IO           // 输入输出错误，如外设读写或通信失败

} ResultT;

#endif
