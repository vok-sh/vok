// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0
// Goal: the minimal native API service in TypeScript syntax over SQLite or PostgreSQL/VokDB (`DATABASE_URL`).
// First: examples/data/objects.vok. Run: `vok live app.ts` (or `vok run app.ts`), then open http://127.0.0.1:8080.
// `vok init --template visits` copies it. Next: examples/app/http/main.vok
import { serve, text, type Request } from "vok/http";
import { open } from "vok/sql";
import {bind} from "@vok/app/server";

sys.makeDirectories("data");
const db = open(process.env.DATABASE_URL ?? "data/visits.db");
db.exec("CREATE TABLE IF NOT EXISTS visits (path TEXT)");
// Port 8080 on this machine, or PORT on LISTEN where a host sets them (VokCloud, a container).
serve(bind(8080)!, (request: Request) => {
  try {
    db.query("INSERT INTO visits VALUES ($1)", [request.path]);
    const count = db.query("SELECT count(*) FROM visits", []).rows[0][0];
    return text(200, `Hello! You are visitor ${count}.\n`);
  } catch (why) {
    // The visitor gets an answer, and the server goes on. The log says why.
    console.error(`visits: ${why.message}`);
    return text(503, "The visits cannot be counted now.\n");
  }
});
