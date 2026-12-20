# @vok/db

VokDB (`db/` and `db/ml/`): the transactional, analytical, vector, and in-database machine learning engine of Vok, with native PostgreSQL and Redis/KV wire compatibility and the `vok db` server plugin.

```sh
vok db serve --port 5432 --password secret   # start PostgreSQL-16-wire + columnar SQL server
psql postgres://vok:secret@127.0.0.1:5432/vok -c "SELECT 1;"
```

```ts
import * as Model from "@vok/model/model";
import * as Store from "@vok/model/store";
import {open, connection} from "@vok/db";
```

## Layout

- `db/core/`: transactional storage engine (`engine.vok`), MVCC snapshot isolation, write-ahead log (`log.vok`) and change feed (`journal.vok`), tables and columnar segments (`table.vok`, `segment.vok`), HNSW/IVF vector indexes (`vector.vok`), and online backup (`backup.vok`).
- `db/sql/`: SQL binder (`bind.vok`), cost-based planner (`plan.vok`), vectorized and JIT-compiled query execution (`exec/`), DDL/DML engines (`ddl.vok`, `select.vok`), system catalogs (`catalog/`), and built-in scalar/aggregate/window/JSON functions (`functions/`).
- `db/kv/`: Redis-compatible key-value engine (`local.vok`, `server.vok`, `json.vok`, `search.vok`, `streams.vok`) with embedded Lua 5.1 scripting (`@vok/vm/lua`).
- `db/pg/` and `db/server/`: PostgreSQL v3 wire protocol (`wire.vok`), connection router and cluster manager (`cluster.vok`), HTTP/gRPC/Elasticsearch-compatible endpoints (`server.vok`, `elastic.vok`), and logical replication.
- `db/ingest/`: bulk ingestion and migration connectors (`migrate.vok`, `stripe.vok`, `starrocks.vok`, `otlp.vok`).
- `db/ml/` (`package: db-ml`): PostgresML-compatible in-database machine learning (`CREATE EXTENSION pgml`), SQL model training, text chunking (`chunk.vok`), embeddings (`embed.vok`), and LLM generation on `@vok/ai`.

## Architectural Rules

- `@vok/db/PATH` resolves to `db/PATH.vok` (`@vok/db` resolves to `db/main.vok`). Distributed as the modular `@vok/db` component (`libvok_db.so`, `libvok_db-ml.so`, and `libvok_tool_db.so` plugin invoked via `vok db`).
- `db` never imports `ai` or `hw` directly; all `pgml` AI/ML integration lives in the `db-ml` package (`db/ml/` and `db/pg/main.vok`) so applications using embedded SQL do not link GPU/model runtimes unless requested.

## In-Database ML (`pgml`)

`vok db serve` links `pgml` automatically. When using `@vok/db` embedded in your own Vok program, attach `pgml` to the `Conn` before running `CREATE EXTENSION pgml`:

```ts
import {open, connection} from "@vok/db";
import {pgml} from "@vok/db/ml/pgml";
import {modelsFolder, serverModels} from "@vok/db/ml/embed";

let c = connection("postgres");
c.pgml = pgml(serverModels(modelsFolder()), undefined);
```

- **Models & Environment**: Download local embedding/LLM models with `vok pull <repo>`. The models folder defaults to `$VOK_MODELS` (or the shared user models folder) and can be overridden or disabled via `$VOKDB_MODELS` (`VOKDB_MODELS=none` disables local models). Remote/local `pgml.transform` generation falls back to `$VOK_AI_MODEL` (or `$AI_MODEL` with `$AI_URL` / `$AI_API_KEY`).
- **Scope**: Classical ML (`pgml.train`, `predict`, `export_onnx`, `import_onnx`, `mlflow_model`), chunking, embeddings, ranking, and `pgml.transform` are implemented; `pgml.generate`, `pgml.tune`, and Hugging Face `pgml.load_dataset` sources are not yet available (built-in `load_dataset` supports `diabetes`, `digits`, `iris`, `linnerud`, `wine`, and `breast_cancer`).

## Documentation

- Guides: [data guide](https://vok.sh/docs/platform/data), [vector search](https://vok.sh/docs/platform/vector), [server](https://vok.sh/docs/guides/vokdb-server), [machine learning](https://vok.sh/docs/platform/ml)
- Internals & Operations: [design](../docs/internals/database.md), [SQL ML internals](../docs/internals/sql-ml.md), [data safety](https://vok.sh/docs/platform/data-safety)
- Repository rules: [packages](../structure/packages), [contributor guide](../AGENTS.md)
