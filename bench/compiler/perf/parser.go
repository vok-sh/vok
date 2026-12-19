// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0
package main

import (
	"fmt"
	"os"
	"strconv"
)

func main() {
	count, err := strconv.Atoi(os.Args[2])
	if err != nil { panic(err) }
	text := os.Args[1]
	var checksum int64
	for i := 0; i < count; i++ {
		var n int64
		for pos := i % 2; pos < len(text); pos++ {
			c := text[pos]
			if c == ',' { checksum += n; n = 0 } else { n = n*10 + int64(c) - 48 }
		}
		checksum += n
	}
	fmt.Println(checksum)
}
