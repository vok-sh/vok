// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// PROGRAM MODE ITERATIONS: the operations of ../operations.vok with Go's standard library, and the output of ../run.vok.
// SDK_PAYLOAD names the JSON document that the modes with an input read.
package main

import (
	"bytes"
	"compress/flate"
	"compress/gzip"
	"crypto/sha256"
	"encoding/json"
	"fmt"
	"hash/crc32"
	"io"
	"math"
	"os"
	"runtime"
	"strconv"
	"time"
)

func must(err error) {
	if err != nil {
		fmt.Fprintln(os.Stderr, err)
		os.Exit(1)
	}
}

func compressed(data []byte) []byte {
	var out bytes.Buffer
	w := gzip.NewWriter(&out)
	_, err := w.Write(data)
	must(err)
	must(w.Close())
	return out.Bytes()
}

func encoded(text string) []byte {
	out, err := json.Marshal(text)
	must(err)
	return out
}

func operate(mode string, data []byte, i int64) int64 {
	var out []byte
	switch mode {
	case "integer":
		out = strconv.AppendInt(nil, i%10000-5000, 10)
	case "integer64":
		out = strconv.AppendInt(nil, math.MaxInt64-i, 10)
	case "string":
		out = encoded("Product electronics sale new")
	case "escaped":
		out = encoded("Product \"electronics\"\\sale\n한글\u2028")
	case "parse":
		var value any
		must(json.Unmarshal(data, &value))
		return int64(value.(map[string]any)["count"].(float64))
	case "crc32":
		return int64(crc32.ChecksumIEEE(data))
	case "sha256":
		sum := sha256.Sum256(data)
		out = sum[:]
	case "gunzip":
		r, err := gzip.NewReader(bytes.NewReader(data))
		must(err)
		out, err = io.ReadAll(r)
		must(err)
	case "deflate":
		var made bytes.Buffer
		w, err := flate.NewWriter(&made, flate.DefaultCompression)
		must(err)
		_, err = w.Write(data)
		must(err)
		must(w.Close())
		out = made.Bytes()
	default:
		out = compressed(data)
	}
	return int64(len(out)) + int64(out[0]) + int64(out[len(out)-1])
}

func main() {
	mode := os.Args[1]
	iterations, err := strconv.ParseInt(os.Args[2], 10, 64)
	must(err)
	var data []byte
	if file := os.Getenv("SDK_PAYLOAD"); file != "" {
		data, err = os.ReadFile(file)
		must(err)
	}
	fmt.Printf("input_bytes=%d gzip_bytes=%d\n", len(data), len(compressed(data)))
	if mode == "gunzip" {
		data = compressed(data)
	}
	var checksum int64
	started := time.Now()
	for i := int64(0); i < iterations; i++ {
		checksum += operate(mode, data, i)
	}
	elapsed := time.Since(started)
	fmt.Printf("%s ns/op=%f checksum=%d\nversion=%s\n", mode, float64(elapsed.Nanoseconds())/float64(iterations), checksum, runtime.Version())
}
