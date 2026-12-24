---
description: Built-in zero-dependency document, 3D, media, serialization formats, and network protocols in the Vok SDK.
---
# SDK formats, 3D engines, and network protocols

The Vok standard library (`vok/*`) ships pure-Vok implementations of document parsers, binary wire encodings, 3D asset loaders, and modern network protocols so native binaries require zero Python, C++, or npm third-party packages.

## Documents and structured formats

| Module | Purpose | Key entry points |
| --- | --- | --- |
| `vok/pdf` | Extract page text and generate multi-page PDF tables (`PROTECTED` encryption supported) | `Pdf.text`, `Pdf.report`, `Pdf.protectedReport`, `Pdf.searchable` |
| `vok/xlsx` | Read spreadsheet rows and build multi-sheet `.xlsx` workbooks with typed cells | `Xlsx.sheet`, `Xlsx.workbook`, `Xlsx.rows`, `Xlsx.serial` |
| `vok/office` | Inspect and extract OpenXML office document content | `Office.*` |
| `vok/protobuf` | Schema-free protobuf binary wire encoder/decoder (varint, fixed32/64, length-delimited) | `Protobuf.encode`, `Protobuf.varintField`, `Protobuf.bytesField` |
| `vok/cbor` | Deterministic RFC 8949 CBOR encoder and streaming decoder | `Cbor.encode`, `Cbor.decode`, `Cbor.read` |
| `vok/erasure` | Galois-field Reed-Solomon and LRC erasure coding for durable storage | `Erasure.reedSolomon`, `Erasure.lrc`, `Code.encode`, `Code.rebuild` |
| `vok/csv` · `vok/jinja` · `vok/npy` | CSV parser, Jinja-compatible template renderer, NumPy `.npy` array reader/writer | `Csv.*`, `Jinja.*`, `Npy.*` |

For zero-reflection typed JSON codecs generated from your own Vok record definitions, use [`vok codec`](command-line.md#generate-json-codecs).

### Quick example: PDF report & XLSX workbook

```typescript vok
import * as Pdf from "vok/pdf";
import * as Xlsx from "vok/xlsx";

function buildExports(): void {
    let report = Pdf.report("Quarterly Summary", ["Item", "Amount"], [false, true]);
    report.row(["Compute", "1200"]);
    const pdfBytes = report.finish();

    let sheet = Xlsx.sheet("Summary", ["Item", "Amount"]);
    sheet.row([{ kind: "text", v: "Compute" }, { kind: "number", v: "1200" }]);
    const xlsxBytes = Xlsx.workbook([sheet]);
    console.log(`pdf=${pdfBytes.length} xlsx=${xlsxBytes.length}`);
}
```

## 3D, geometry, and media formats

| Area | Modules | Provides |
| --- | --- | --- |
| 3D scenes & skins | `vok/gltf`, `vok/alembic`, `vok/bvh`, `vok/rigging`, `vok/retarget`, `vok/motion` | Full glTF/GLB parser (`gltf.test.vok`), Alembic caches, BVH motion capture, skeletal rigging and retargeting |
| Meshes & textures | `vok/meshopt`, `vok/ply`, `vok/geometry`, `vok/ktx` | Mesh optimization, PLY point clouds, geometry primitives, KTX2/GPU texture containers |
| Video, audio & archives | `vok/mp4`, `vok/wav`, `vok/image`, `vok/archive`, `vok/iso`, `vok/fat`, `vok/gpt`, `vok/cpio`, `vok/cab` | Pure-Vok MP4/WAV/image framing, zip/tar, and disk/archive image readers |

## Network protocols

| Module | Protocol / capability | Notes |
| --- | --- | --- |
| `vok/http` · `vok/http3` | HTTP/1.1, HTTP/2, HTTP/3 routing, pre-compressed assets, progressive streaming | Default web and RPC transport over HTTP/1.1 and HTTP/2 (`Http.compressed`, `Http.assetReply`); a program opens HTTP/3 itself (`Http3.open`) |
| `vok/quic` | Pure-Vok QUIC framing, varints (`putVar`/`takeVar`), loss recovery (`vok/recovery`), TLS 1.3 (`vok/tls`) | Backing transport for `vok/http3` and low-latency streams |
| `vok/webrtc` | ICE/SDP signaling, encrypted SRTP media & data channel peer (`Webrtc.answer`) | Real-time peer media and telemetry without native C++ libwebrtc |
| `vok/webpush` | RFC 8291 / VAPID encrypted Web Push delivery (`Webpush.vapid`, `Webpush.push`) | Standards-compliant browser push notifications |
| `vok/grpc` · `vok/acme` · `vok/cdp` | gRPC framing, ACME automated TLS certificate issuance, Chrome DevTools Protocol client | Service RPCs, zero-config HTTPS, and headless browser automation |
| `vok/dbus` · `vok/mail` · `vok/mesh` | D-Bus desktop/system IPC, SMTP/SES mail client, encrypted overlay mesh networking | OS integration, transactional email, and node-to-node tunnels |

## Native FFI capability isolation

Packages cannot call raw C symbols (`extern` / `_mem_*`) silently. Any package calling native C functions must declare the exact permitted library and symbol names under `"native"` in its manifest (`vok.json` / `package.json`), otherwise the compiler refuses the call at build time with `E_MODULE`. See [C and C++ interop](c-cpp.md) and [Packages](packages.md).
