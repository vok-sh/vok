// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// The program names the compiler and Tokio version that built it.
fn main() {
    let rustc = std::env::var("RUSTC").expect("cargo sets RUSTC");
    let out = std::process::Command::new(rustc).arg("--version").output().expect("rustc runs");
    println!("cargo:rustc-env=TASKS_RUSTC={}", String::from_utf8_lossy(&out.stdout).trim());
    let lock = std::fs::read_to_string("Cargo.lock").unwrap_or_default();
    let mut tokio = "1".to_string();
    let mut lines = lock.lines();
    while let Some(line) = lines.next() {
        if line.trim() == "name = \"tokio\"" {
            if let Some(next) = lines.next() {
                if let Some(v) = next.trim().strip_prefix("version = \"").and_then(|s| s.strip_suffix('"')) {
                    tokio = v.to_string();
                    break;
                }
            }
        }
    }
    println!("cargo:rustc-env=TASKS_TOKIO={tokio}");
    println!("cargo:rerun-if-changed=build.rs");
    println!("cargo:rerun-if-changed=Cargo.lock");
}
