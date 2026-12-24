// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// PROGRAM MODE ITERATIONS: the operations of ../operations.vok with the crates that Rust programs use for them, and the
// output of ../run.vok. SDK_PAYLOAD names the JSON document that the modes with an input read.
use flate2::{read::GzDecoder, write::DeflateEncoder, write::GzEncoder, Compression};
use sha2::{Digest, Sha256};
use std::io::{Read, Write};
use std::time::Instant;

fn compressed(data: &[u8]) -> Vec<u8> {
    let mut made = GzEncoder::new(Vec::new(), Compression::default());
    made.write_all(data).unwrap();
    made.finish().unwrap()
}

fn operate(mode: &str, data: &[u8], i: i64) -> i64 {
    let out: Vec<u8> = match mode {
        "integer" => itoa::Buffer::new().format(i % 10000 - 5000).as_bytes().to_vec(),
        "integer64" => itoa::Buffer::new().format(i64::MAX - i).as_bytes().to_vec(),
        "string" => serde_json::to_vec(std::hint::black_box("Product electronics sale new")).unwrap(),
        "escaped" => serde_json::to_vec(std::hint::black_box("Product \"electronics\"\\sale\n한글\u{2028}")).unwrap(),
        "parse" => {
            let value: serde_json::Value = serde_json::from_slice(data).unwrap();
            return value["count"].as_i64().unwrap();
        }
        "crc32" => return i64::from(crc32fast::hash(data)),
        "sha256" => Sha256::digest(data).to_vec(),
        "gunzip" => {
            let mut out = Vec::new();
            GzDecoder::new(data).read_to_end(&mut out).unwrap();
            out
        }
        "deflate" => {
            let mut made = DeflateEncoder::new(Vec::new(), Compression::default());
            made.write_all(data).unwrap();
            made.finish().unwrap()
        }
        _ => compressed(data),
    };
    out.len() as i64 + i64::from(out[0]) + i64::from(out[out.len() - 1])
}

fn main() {
    let args: Vec<String> = std::env::args().collect();
    let mode = args[1].as_str();
    let iterations: i64 = args[2].parse().unwrap();
    let mut data = match std::env::var("SDK_PAYLOAD") {
        Ok(file) if !file.is_empty() => std::fs::read(file).unwrap(),
        _ => Vec::new(),
    };
    println!("input_bytes={} gzip_bytes={}", data.len(), compressed(&data).len());
    if mode == "gunzip" {
        data = compressed(&data);
    }
    let mut checksum = 0i64;
    let started = Instant::now();
    for i in 0..iterations {
        checksum = checksum.wrapping_add(operate(mode, std::hint::black_box(&data), i));
    }
    let elapsed = started.elapsed();
    println!("{} ns/op={} checksum={}", mode, elapsed.as_nanos() as f64 / iterations as f64, checksum);
    println!("version={}", env!("HOT_RUSTC"));
}
