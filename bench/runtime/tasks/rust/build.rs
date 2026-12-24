// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// The program names the compiler that built it.
fn main() {
    let rustc = std::env::var("RUSTC").expect("cargo sets RUSTC");
    let out = std::process::Command::new(rustc).arg("--version").output().expect("rustc runs");
    println!("cargo:rustc-env=TASKS_RUSTC={}", String::from_utf8_lossy(&out.stdout).trim());
    println!("cargo:rerun-if-changed=build.rs");
}
