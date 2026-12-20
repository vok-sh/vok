# Vok Storage (`@vok/storage`)

Apache-2.0 disk, ordered-record, and S3-compatible object storage primitives shared by VokDB (`db/`) and VokFS (`fs/`).

## Modules

| File | Role |
| --- | --- |
| `disk.vok` | Buffered disk I/O (`vok/system`), space/IO resource policies (`hostPolicy`, `diskOf`), crash-safe fsync, and fault injection |
| `store.vok` | Append-only WAL segments, checksummed frames, checkpoints, and crash recovery |
| `ordered.vok` | Copy-on-write B+tree index with ordered range scans, checkpoints, and point-in-time snapshots |
| `object.vok` | Content-addressed object store, multipart uploads, range reads, and garbage collection |
| `catalog.vok` | Bucket, object metadata, and prefix-listing catalog |
| `s3.vok` | S3-compatible HTTP gateway, SigV4 verification, presigned URLs, and XML/range responses |
| `access.vok` | Bucket/prefix access policies and scoped credential checks |
| `codec.vok` | Binary framing, compression, and CRC/checksum codecs |

## Usage

Import modules directly from `@vok/storage/*`, or run the CLI gateway via `@vok/fs` (`vok storage --help`):

```typescript vok
import {hostPolicy, diskOf} from "@vok/storage/disk";
```

Tests live under [`tests/fs/`](../tests/fs/) and [`tests/db/`](../tests/db/).
