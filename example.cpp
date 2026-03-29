#include <iostream>
#include <string>
#include "rust_config.h"

// 辅助函数：打印配置结果
void print_config(const AppConfig* config) {
    std::cout << "--- 解析结果 ---" << std::endl;
    std::cout << "Thread Number: " << config->thread_number << std::endl;
    std::cout << "BC Sieve: " << config->bc.sieve << ", PTT: " << config->bc.ptt_sieve << std::endl;
    std::cout << "QP Enable: " << config->qp.enable << ", Skill Sieve: " << config->qp.skill_sieve << std::endl;
    std::cout << "Copy to new: " << config->copy_to_new << std::endl;
    std::cout << "----------------\n" << std::endl;
}

int main() {
    std::cout << "=== 测试 1: 正常的 JSON 解析 ===" << std::endl;
    // 使用 C++11 的 Raw String 方便地编写多行 JSON
    std::string valid_json = R"({
        "thread_number": 32,
        "bc": {"sieve": 4100, "ptt_sieve": 4500},
        "qp": {"enable": 1, "sieve": 5700, "skill_sieve": 300},
        "copy_to_new": 1
    })";

    AppConfig* config1 = parse_config_json(valid_json.c_str());
    if (config1 != nullptr) {
        print_config(config1);
        // 【重要】用完后交还给 Rust 释放内存
        free_config(config1);
        config1 = nullptr; // 避免悬空指针
    }

    std::cout << "=== 测试 2: 触发 Rust 的防呆报错 (未知字段) ===" << std::endl;
    // 故意将 thread_number 拼写错为 threadd_number
    std::string typo_json = R"({
        "threadd_number": 16,
        "bc": {"sieve": 4100, "ptt_sieve": 4500}
    })";

    AppConfig* config2 = parse_config_json(typo_json.c_str());
    if (config2 == nullptr) {
        std::cout << "C++ 侧检测到 config2 为空指针，已安全拦截异常！(具体错误请看上方的 stderr 输出)\n" << std::endl;
    }

    std::cout << "=== 测试 3: 恶意的/损坏的 JSON 数据 ===" << std::endl;
    // 故意少写一个大括号，并传入非法类型
    std::string bad_json = R"({
        "thread_number": "我不小心写成了字符串",
        "bc": {"sieve": 4100
    )";

    AppConfig* config3 = parse_config_json(bad_json.c_str());
    if (config3 == nullptr) {
         std::cout << "C++ 侧检测到 config3 为空指针，成功防止了程序崩溃！\n" << std::endl;
    }

    std::cout << "=== 测试 4: TOML 格式解析 ===" << std::endl;
    std::string valid_toml = R"(
        thread_number = 64
        copy_to_new = 1

        [bc]
        sieve = 5000
        ptt_sieve = 5500

        [qp]
        enable = 1
        sieve = 6000
        skill_sieve = 400
    )";

    AppConfig* config4 = parse_config_toml(valid_toml.c_str());
    if (config4 != nullptr) {
        print_config(config4);
        free_config(config4);
    }

    return 0;
}
