---
description: Build a server-rendered web app with VokApp.
---
# Build web apps with VokApp

Start with [the native Todo app](https://github.com/vok-sh/vok/tree/main/examples/apps/todo-vok).
For TypeScript, use the [Todo lab](../labs/todo-app.md). Run `vok doc --compact` for a short reference.

```sh
vok init my-app --template todo
cd my-app
vok live main.vok
```

Open `http://127.0.0.1:8080` in two tabs. Add an item in one tab and check the other.

## Choose your authoring mode

Choose an entry file and model declaration. The page parser accepts both URL and table spellings in either app.

| Mode | Entry file | Model & `.vhtml` syntax | Best for |
| --- | --- | --- | --- |
| **Native Vok** (recommended) | `main.vok` | `@Model.Table`, `.tables`, `pages/` + `Pages.appOn(...)`; `.vhtml` uses `let q = "" @url;` and `table<T>("id desc")` | Production apps, embedded VokDB, Gate RBAC, custom actions, webhooks |
| **TypeScript** | `app.ts` | `schema<T>(name, { ... }, opts)`, `pages/` + `app(...)`; `.vhtml` uses `let q: string = url("");` and `table(Todo, "id desc")` | Quick TypeScript prototypes, Node/Bun/Deno interop |
| **Low-level HTTP** (below VokApp) | `main.vok` | `Server.routes<C>()...build(config)` | Custom proxies, raw HTTP/streaming hosts |

```vok sketch
// main.vok — native Vok app entry (pages/ directory routing, .tables, SQLite at data/app.db)
import {app} from "@vok/app";
import {tables} from "./.tables";
import {site} from "./pages/.routes";

function main(): i64 {
    return app({ site, tables: tables() }).listen(8080);
}
```

### Thread-safe custom actions (`app.actions`)

`app.actions(...)` runs its factory on each serving thread. Construct `Model.action(...)` values inside the factory function rather than capturing pre-built module-level `const` actions:

```vok sketch
function appActions(): Vec<Model.AnyAction<Pages.Context>> {
    const publish = Model.action<Pages.Context, PublishIn, PublishOut>(
        "publish", "Publish an item", (ctx, input) => { ... }
    );
    return [publish.any];
}
const app = Pages.appOn(site, shapes, "data", store, undefined).actions(() => appActions());
```

### Switching from SQLite to embedded VokDB (`@vok/embedded`)

Install the embedded VokDB component non-interactively:

```sh
vok component add embedded --yes
```

Then replace `Sql.open(...)` + `Pages.appOn(...)` with `DbApp.app(...)` from `@vok/db/app` (the component package `@vok/embedded` provides the `@vok/db`, `@vok/db/local`, and `@vok/db/app` import namespaces):

```vok sketch
import * as DbApp from "@vok/db/app";
import {tables} from "./.tables";
import {site} from "./pages/.routes";

function main(): i64 {
    const app = DbApp.app(site, tables(), "data"); // third argument defaults to "data"
    return app.listen(8080); // honors PORT and LISTEN/HOST environment variables
}
```

### Move to PostgreSQL

Pass the same shapes and a PostgreSQL URL to `Sql.open` with `Pages.appOn` to omit the
embedded engine. If you keep `DbApp.app`, its store reads `DATABASE_URL` before the folder.
Use `pool=N` in the URL to limit connections per process. Budget for every replica and migration job.

1. Run `db.plan(shapes)` against the target. Review the SQL before `db.install(shapes)`.
2. Transfer the rows and grants separately. Compare keys, counts and restricted reads.
3. Test concurrent checkout, rejection rollback and searches with known result IDs.
   VokDB uses `@Model.Search` indexes for typeahead. SQLite uses substring matching.
   PostgreSQL needs its own search implementation for this feature.
4. Stop writes for the final sync. Switch the URL and check reads on each replica.
   Keep the old store until you can account for every new write on rollback.

## Guides

- [Routing and components](app-routing.md)
- [Forms, actions and search](app-forms.md)
- [Live views and responses](app-live.md)
- [Sessions and access policies](app-access.md)
- [Testing and deployment](app-deploy.md)

Start with `vok init notes --template todo` for native Vok or `vok init notes --template todo-ts`
for TypeScript. Both start on SQLite (`data/app.db`). On a new Linux system install its library first (`sudo apt install libsqlite3-0`).
The first build
compiles the libraries once and caches them. For embedded VokDB, use the native project and
replace the SQLite setup with `DbApp.app(site, tables()).threads(2).listen(8080)` (omitting the optional third data-folder argument defaults to `"data"`)
from `import * as DbApp from "@vok/db/app";`. Use a VokDB folder as `DATABASE_URL` and
remove the SQLite seed script if you start with an empty database.

> **CSS tokens in `.vhtml`:** `<style>` blocks in `.vhtml` are checked at compile time against the VokApp design tokens (for example `var(--s-3)` or `var(--accent)` instead of raw pixel lengths or hex colors). See [Design screens](design.md) and the [VHTML reference](../reference/vhtml.md#6-style).

## What VokApp is

Use `@vok/app` for web applications and `vok/NAME` for standard modules.

| Module | Use it for |
| --- | --- |
| `vok/http` | The HTTP server (`serve`), `Request`, `Response`, headers, streamed replies; routes (`router`, `Route`, `resolve`, `href`), CORS (`Cors`, `corsHeaders`, `withCorsHeaders`, `corsPreflight`), same-origin (`sameOrigin`, `crossSite`), extractors (`jsonReply<T>`, `jsonBody<T>`, `formBody`, `queryOf`), redirects, cookies, static files, URL encoding, gzip |
| `vok/html` | The `Html` type that markup compiles to, `each`, `when`, `Shadow` (declarative shadow DOM) |
| `@vok/app` | VokApp: what an app is written with: pages (`Pages`), components, forms, actions, live views, content and data views |
| `@vok/app/server` | Low-level host below VokApp: the shell, fluent routes (`Server.routes<C>()`: `.get`/`.post`/`.put`/`.patch`/`.del`, `.nest`, `.merge`, `.before`, `.wrap`, `.protectOrigin`, `.cors`, `.limit`, `.cached`, `.notFound`, `.methodNotAllowed`, `.build(config)` with `compress`, `security`, `origin`, `protectOrigin`; `Compiled.handle`), `Server.SecurityHeaders`, `Server.renderCache`, static pages (`Server.prerender`) and listening (`Server.listen`) |
| `@vok/model/model` | The record model: annotations, `Shape`, input checks, `Rejection`, DDL and JSON ([Model your data](model.md)) |
| `@vok/model/data` | The app's database: `Data.open` gives a `Db` with every verb; `Engine` ([Data access](data-access.md)) |
| `@vok/model/query` | Typed reads: `Query.from<R>()` gives a `Query<R>` ([Data access](data-access.md#query-what-to-read)) |
| `vok/sql/sqlite` | An embedded SQLite database |
| `vok/security` | Signed claim tokens (`Security.signClaims<T>`, `Security.verifyClaims<T>`) and password hashing |
| `vok/tls` | HTTPS with your certificate |
| `vok/test` | vitest's `test` and `expect` for `X.test.vok` files (also as `vitest`) |

Pages and screens are `.vhtml` files ([VHTML](../reference/vhtml.md)). Inline markup in a `.vok` expression uses TSX
syntax. Both compile to the writes of `vok/html`.

- A lowercase tag writes HTML.
- A capitalized tag calls a typed component function.
- `{value}` writes escaped text. Strings, integers, floats and `Html` values can be children.
- A markup expression has the type `Html`. Its bytes are in `.markup`.

## Explanation: how VokApp differs from Next.js

### Server HTML is the state

In Next.js, the server renders React components to HTML. Then the browser downloads the
component code and the serialized props, and hydrates the page: React builds its tree again
and attaches the event handlers.

In VokApp, a component is a function that writes escaped HTML bytes on the server. Nothing
goes to the browser except the HTML, and the scripts that you add yourself. There is no hydration
step, because there is no client tree to build. A page works before any script loads, and it
works with JavaScript disabled. Interaction is added at small boundaries, with native controls
and Web Components that use the DOM that the server sent.

The cost is that a page does not change in the browser without a new request, a stream or your
own script. VokApp keeps the authoritative state on the server, and the browser keeps only
local interaction state.

### Routes come from `pages/` files

A Next.js route is a file path, and VokApp apps follow the same convention via the `pages/` directory (`./pages/.routes` and `./.tables`), compiled into one native router at build time without manual route registration:

- `pages/index.vhtml`, `pages/blog/[slug].vhtml`, `pages/[...path].vhtml`, and `pages/404.vhtml` map directly to URLs, wrapped by nested `pages/_layout.vhtml` files.
- `pages/_middleware.vok` protects route subtrees, and `pages/api/*.vok` handles custom HTTP endpoints (`export function handle(props: Pages.Props): Http.Response`).
- Typed links use `Pages.href(path, query)` and `Pages.queried<T>(query, initial)`.
- For low-level hosts below VokApp (proxies, standalone API servers), `Server.routes<C>()` composes `.get`/`.post`/`.put`/`.patch`/`.del`, `.nest`, `.merge`, `.before`, `.wrap`, `.protectOrigin`, `.cors`, `.limit`, and `.cached`, then compiles with `.build(config)` (`compress`, `security`, `origin`, `protectOrigin`) into `Compiled.handle(ctx, request)`. Extractors decode inputs and replies into typed records (`Http.jsonBody<T>`, `Http.jsonReply`, `Http.formBody`, `Http.queryOf`), and 404, 405 with `Allow`, `OPTIONS` preflight, CORS on 404/405, and `HEAD` come from `Compiled.handle`.

### Actions are ordinary typed functions

A Next.js Server Action is a function that the framework calls through a generated endpoint. In
VokApp, the form posts to a declared route, and the handler is an ordinary function with
typed inputs and a typed `Response`. The form works without JavaScript. Validation stays on the
server, and the answer follows Post/Redirect/Get: `303` on success, `422` with the form on
failure.

VokApp goes one step further: an Action is derived from one record type, with its validation, its
form, its JSON answer and its agent tool description ([VokApp](https://vok.sh/vokapp)).

### One process, native code

A VokApp app compiles to one native executable. The HTTP server, the router, the HTML
writer and the database driver are in the same program. There is no Node.js runtime and no
separate bundler.

## Where to go next

- [Design screens](design.md): the parts, tokens and themes that every screen is made of.
- [Command line guide](command-line.md): `check`, `test`, `build`, `live` and packages.
- [Start with Vok](../quickstart.md) to install the CLI and build your first program.
- [Packages](packages.md): split an app into modules with a pinned manifest.
- [VokApp](https://vok.sh/vokapp): models, Actions, live views and the CMS.
- [Model your data](model.md): record declarations, validation, migrations and access policy.
- [Data access](data-access.md): the DAL, typed queries, external databases, transactions and live feeds.
- The official examples ([the examples index](https://github.com/vok-sh/vok/blob/main/examples/README.md)): `examples/apps/todo-vok` (native `pages/` app), `examples/apps/todo` (TypeScript `pages/` app), `examples/app/service` (API over SQL), and `examples/app/http` (low-level HTTP below VokApp).
