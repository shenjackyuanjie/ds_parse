# Rust Config Parser (C++ FFI)

这是一个使用 Rust 编写的高性能、内存安全的 JSON / TOML 配置文件解析器。
它被编译为动态链接库（Shared Library），并提供安全的 C API 供 C/C++ 项目调用。

## 核心优势

1. **绝对安全**：彻底消除了 C++ 手写字符串解析带来的缓冲区溢出、越界访问和非法转换崩溃风险。
2. **极其精确的报错**：内置 Serde 框架，任何 JSON/TOML 的语法错误、类型错误、拼写错误都会被精准定位（行/列号）并打印到控制台的 `stderr` 中，极大降低 Debug 成本。
3. **健壮的容错性**：支持字段缺省。如果没有在配置文件中声明某个参数，解析器会自动赋予 `0` 作为默认值，无需 C++ 端编写繁琐的判空逻辑。

## 项目结构

```text
.
├── Cargo.toml          # Rust 项目配置文件
├── src/
│   └── lib.rs          # Rust 核心解析逻辑与 FFI 接口导出
├── include/
│   └── rust_config.h   # 提供给 C++ 侧的头文件
├── main.cpp            # C++ 调用演示代码
└── README.md
```

## 编译与运行指南

### 第一步：编译 Rust 动态库

确保你的系统已安装 Rust 工具链 (`rustup`, `cargo`)。

在项目根目录下运行：
```bash
cargo build --release
```
编译完成后，动态库会生成在 `target/release/` 目录下：
*   **Linux**: `libconfig_parser.so`
*   **Windows**: `config_parser.dll` 和 `config_parser.dll.lib`
*   **macOS**: `libconfig_parser.dylib`

### 第二步：编译 C++ 示例代码

你可以使用 `g++` 或 `clang++` 将 C++ 代码与 Rust 生成的动态库链接起来。

**以 Linux 为例：**

1. 将动态库拷贝到当前目录（或设置库路径）：
   ```bash
   cp target/release/libconfig_parser.so .
   ```

2. 编译 C++ 代码并链接库 (`-lconfig_parser` 指代 `libconfig_parser.so`，`-L.` 表示在当前目录搜索库)：
   ```bash
   g++ -std=c++11 main.cpp -I./include -L. -lconfig_parser -o demo_app
   ```

3. 运行程序（需要告诉系统动态库在哪，使用 `LD_LIBRARY_PATH`）：
   ```bash
   LD_LIBRARY_PATH=. ./demo_app
   ```

## ⚠️ 极其重要的 FFI 内存安全规范

在使用本库时，请所有 C++ 开发者严格遵守以下规则：

1. **谁分配，谁释放**：
   `parse_config_json` 和 `parse_config_toml` 返回的 `AppConfig*` 指针是由 Rust 的内存分配器在堆上创建的。**绝对禁止**在 C++ 中对其使用 `delete` 或 `free()`！
   你必须使用本库提供的导出函数 `free_config(ptr)` 来归还内存。建议在实际 C++ 项目中将其封装为 `std::unique_ptr` 配合自定义 Deleter，以实现 RAII 自动释放。

2. **空指针检查**：
   如果解析失败（无论是因为格式错误、类型不匹配，还是传入了乱码字符串），Rust 都会在终端 (`stderr`) 打印详细的红色警告信息，并返回 `nullptr`。在访问返回的结构体字段前，**必须判空**。

3. **只读访问**：
   虽然返回的结构体在 C++ 端可以修改，但最佳实践是将其视为只读配置 (`const AppConfig*`)，避免发生预期外的内存同步问题。
