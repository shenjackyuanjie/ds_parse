use serde::{Deserialize, Serialize};
use std::ffi::{CStr, c_char};

// ==========================================
// 日志宏定义 (输出到 stderr，不会污染 C++ 的正常 stdout 输出)
// ==========================================
macro_rules! log_error {
    ($($arg:tt)*) => {
        eprintln!("[Rust Config 解析错误] {}", format_args!($($arg)*));
    };
}

macro_rules! log_warn {
    ($($arg:tt)*) => {
        eprintln!("[Rust Config 解析警告] {}", format_args!($($arg)*));
    };
}

macro_rules! log_info {
    ($($arg:tt)*) => {
        eprintln!("[Rust Config 解析信息] {}", format_args!($($arg)*));
    };
}

// ==========================================
// 1. 数据结构定义
// ==========================================

#[repr(C)]
#[derive(Debug, Deserialize, Serialize, Default)]
pub struct SievePtt {
    #[serde(default)]
    pub sieve: i32,
    #[serde(default)]
    pub ptt_sieve: i32,
}

#[repr(C)]
#[derive(Debug, Deserialize, Serialize, Default)]
pub struct EnableSieve {
    #[serde(default)]
    pub enable: i32,
    #[serde(default)]
    pub sieve: i32,
}

#[repr(C)]
#[derive(Debug, Deserialize, Serialize, Default)]
pub struct EnableSkillSieve {
    #[serde(default)]
    pub enable: i32,
    #[serde(default)]
    pub sieve: i32,
    #[serde(default)]
    pub skill_sieve: i32,
}

#[repr(C)]
#[derive(Debug, Deserialize, Serialize, Default)]
pub struct SieveOnly {
    #[serde(default)]
    pub sieve: i32,
}

// 主配置结构体
#[repr(C)]
#[derive(Debug, Deserialize, Serialize, Default)]
// 💡 强烈建议：开启 deny_unknown_fields。
// 如果 JSON/TOML 里出现了结构体中没定义的字段（比如拼写错误 "threadd_number"），
// 它会直接报错并打印出来，而不是静默忽略。这对查错极其有用！
#[serde(deny_unknown_fields)]
pub struct AppConfig {
    #[serde(default)]
    pub thread_number: i32,

    #[serde(default)]
    pub bc: SievePtt,
    #[serde(default)]
    pub fz: SievePtt,
    #[serde(default)]
    pub wc: SievePtt,
    #[serde(default)]
    pub fs: SievePtt,
    #[serde(default)]
    pub pj: SievePtt,

    #[serde(default)]
    pub two_fc: EnableSieve,
    #[serde(default)]
    pub two_wc: EnableSieve,
    #[serde(default)]
    pub two_rh: EnableSieve,

    #[serde(default)]
    pub qp: EnableSkillSieve,
    #[serde(default)]
    pub qd: EnableSkillSieve,
    #[serde(default)]
    pub pp: EnableSkillSieve,

    #[serde(default)]
    pub pd: SieveOnly,

    #[serde(default)]
    pub copy_to_new: i32,
    #[serde(default)]
    pub run_dup: i32,
}

// ==========================================
// 2. 导出 C API (带详细错误日志)
// ==========================================

#[unsafe(no_mangle)]
pub extern "C" fn parse_config_toml(raw_str: *const c_char) -> *mut AppConfig {
    // 将 toml 的特定错误转换为统一的 String，方便内部函数打印
    parse_internal(raw_str, "TOML", |s| {
        toml::from_str(s).map_err(|e| e.to_string())
    })
}

#[unsafe(no_mangle)]
pub extern "C" fn parse_config_json(raw_str: *const c_char) -> *mut AppConfig {
    // 将 json 的特定错误转换为统一的 String
    parse_internal(raw_str, "JSON", |s| {
        serde_json::from_str(s).map_err(|e| e.to_string())
    })
}

/// 内部核心逻辑
fn parse_internal<F>(raw_str: *const c_char, format_name: &str, parse_func: F) -> *mut AppConfig
where
    F: FnOnce(&str) -> Result<AppConfig, String>,
{
    // 1. 检查空指针
    if raw_str.is_null() {
        log_error!("接收到来自 C/C++ 的空指针 (null pointer)。");
        return std::ptr::null_mut();
    }

    // 2. C 字符串转 Rust 字符串 (UTF-8 校验)
    let c_str = unsafe { CStr::from_ptr(raw_str) };
    let str_slice = match c_str.to_str() {
        Ok(s) => s,
        Err(e) => {
            log_error!("输入字符串包含非法的 UTF-8 字符序列。详细信息: {}", e);
            return std::ptr::null_mut();
        }
    };

    // 3. 检查是否为空字符串 (警告)
    if str_slice.trim().is_empty() {
        log_warn!(
            "输入的 {} 字符串为空或只包含空白符，将返回空指针或解析失败。",
            format_name
        );
    }

    // 4. 执行解析
    match parse_func(str_slice) {
        Ok(config) => {
            log_info!("成功解析 {} 配置文件。", format_name);
            Box::into_raw(Box::new(config))
        }
        Err(err_msg) => {
            // Serde 的报错极其详细，会包含具体的行号、列号和原因
            // 例如: "expected i32 at line 2 column 24"
            log_error!("{} 格式或内容非法:\n    -> {}", format_name, err_msg);
            std::ptr::null_mut()
        }
    }
}

/// # Safety
///
/// 不管他, 这是个 free
#[unsafe(no_mangle)]
pub unsafe extern "C" fn free_config(ptr: *mut AppConfig) {
    if !ptr.is_null() {
        unsafe {
            let _ = Box::from_raw(ptr);
        }
    }
}
