// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0
fn main() {
    let args: Vec<String> = std::env::args().collect();
    let count: usize = args[2].parse().unwrap();
    let mut checksum: i64 = 0;
    for i in 0..count {
        let mut n = 0;
        for &c in &args[1].as_bytes()[i % 2..] {
            if c == b',' { checksum += n; n = 0; }
            else { n = n * 10 + i64::from(c) - 48; }
        }
        checksum += n;
    }
    println!("{}", checksum);
}
