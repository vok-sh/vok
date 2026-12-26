// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// Tasks at scale: the Tokio side of ../main.vok (README.md), on the runtime with one thread.
use std::time::Instant;

fn setting(name: &str, other: usize) -> usize {
    std::env::var(name).ok().and_then(|text| text.parse().ok()).unwrap_or(other)
}

fn main() {
    let n = setting("N", 1000);
    let rounds = setting("ROUNDS", 10);
    let runtime = tokio::runtime::Builder::new_current_thread().build().unwrap();
    runtime.block_on(async {
        let t0 = Instant::now();
        let mut tasks = Vec::new();
        for _ in 0..n {
            tasks.push(tokio::spawn(async move {
                for _ in 0..rounds {
                    tokio::task::yield_now().await;
                }
                1usize
            }));
        }
        let t1 = Instant::now();
        let mut done = 0;
        for task in tasks {
            done += task.await.unwrap();
        }
        let t2 = Instant::now();
        println!("tasks {} spawn {} ms, run+join {} ms", done, (t1 - t0).as_secs_f64() * 1e3, (t2 - t1).as_secs_f64() * 1e3);
    });
    println!("version={}, tokio {}", env!("TASKS_RUSTC"), env!("TASKS_TOKIO"));
}
