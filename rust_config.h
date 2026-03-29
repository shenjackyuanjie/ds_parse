/**
 * @file rust_config.h
 * @brief 由 Rust 核心提供的安全配置文件解析器 (支持 JSON 和 TOML)
 *
 * 警告：本文件中定义的所有结构体内存布局必须与 Rust 端的 #[repr(C)] 严格保持一致！
 * 绝对不要在 C++ 端向这些结构体中添加虚函数 (virtual) 或 std::string 等非 C 标准类型。
 */

#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// 数据结构定义 (对应 Rust 端的嵌套结构体)
// ============================================================================

/**
 * @brief 基础的筛分配置
 */
struct SievePtt {
    int32_t sieve;
    int32_t ptt_sieve;
};

/**
 * @brief 带开关的筛分配置
 */
struct EnableSieve {
    int32_t enable; // 1 表示开启，0 表示关闭
    int32_t sieve;
};

/**
 * @brief 带技能筛分的完整配置
 */
struct EnableSkillSieve {
    int32_t enable;
    int32_t sieve;
    int32_t skill_sieve;
};

/**
 * @brief 仅包含单一筛分值的配置
 */
struct SieveOnly {
    int32_t sieve;
};

/**
 * @brief 应用程序主配置结构体
 *
 * 注意：如果 JSON/TOML 中缺失了某些字段，Rust 端会自动将其初始化为 0。
 * 如果配置了未知的额外字段，Rust 解析器将拒绝解析并在 stderr 打印错误。
 */
struct AppConfig {
    int32_t thread_number;  // 线程数

    // 基础模块配置
    struct SievePtt bc;
    struct SievePtt fz;
    struct SievePtt wc;
    struct SievePtt fs;
    struct SievePtt pj;

    // 二级模块配置
    struct EnableSieve two_fc;
    struct EnableSieve two_wc;
    struct EnableSieve two_rh;

    // 高级过滤配置
    struct EnableSkillSieve qp;
    struct EnableSkillSieve qd;
    struct EnableSkillSieve pp;

    // 其他
    struct SieveOnly pd;

    // 标志位
    int32_t copy_to_new;
    int32_t run_dup;
};


// ============================================================================
// 导出的 API 接口
// ============================================================================

/**
 * @brief 解析 TOML 格式的字符串
 *
 * @param raw_str 以 null 结尾的 UTF-8 C 风格字符串。
 * @return AppConfig* 成功时返回指向堆内存的结构体指针；失败时返回 nullptr。
 *         (失败的详细原因将由 Rust 内部自动打印到 stderr)
 */
struct AppConfig* parse_config_toml(const char* raw_str);

/**
 * @brief 解析 JSON 格式的字符串
 *
 * @param raw_str 以 null 结尾的 UTF-8 C 风格字符串。
 * @return AppConfig* 成功时返回指向堆内存的结构体指针；失败时返回 nullptr。
 */
struct AppConfig* parse_config_json(const char* raw_str);

/**
 * @brief 释放由 Rust 分配的 AppConfig 内存
 *
 * 【极其重要】: 绝对不可以使用 C++ 的 `delete` 或 C 的 `free()` 来释放
 * `parse_config_*` 返回的指针！因为内存是由 Rust 的分配器 (Allocator)
 * 分配的，必须交由 Rust 来释放，否则会导致程序崩溃或内存泄漏。
 *
 * @param ptr 需要释放的配置指针 (传入 nullptr 是安全的，内部会忽略)
 */
void free_config(struct AppConfig* ptr);

#ifdef __cplusplus
} // extern "C"
#endif
