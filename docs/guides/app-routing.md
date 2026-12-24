---
description: Routing and components in a VokApp application.
---
# Routing and components

[Build web apps with VokApp](app.md)

## Organize pages with file-system routing

VokApp organizes applications into a `pages/` directory where the file structure directly defines the application routes ([VHTML reference](../reference/vhtml.md#7-pages-a-folder-of-files-is-a-site)):

| Pattern | Route address | Description |
| --- | --- | --- |
| `pages/index.vhtml` | `/` | The root page of the directory |
| `pages/blog/[slug].vhtml` | `/blog/{slug}` | Dynamic single parameter; read via `params.get("slug")` |
| `pages/docs/[...path].vhtml` | `/docs/{path...}` | Catch-all segment; `docs/[...path].vhtml` matches `/docs/a/b/c` |
| `pages/(admin)/settings.vhtml` | `/settings` | Route group; scopes `_layout.vhtml` without adding to the URL |
| `pages/_layout.vhtml` | (none) | Nested layout wrapping descendant pages at `<slot/>` |
| `pages/_middleware.vok` | (none) | Route middleware; exports `before(props): Option<Http.Response>` |
| `pages/api/[id].vok` | `/api/{id}` | Endpoint handling any method: `export function handle(props)` |
| `pages/404.vhtml` | (none) | Custom not-found error page (status 404) |
| `pages/about.md` | `/about` | Markdown document rendered inside layouts |
| `components/Card.vhtml` | (none) | Capitalized component; auto-imported without explicit `import` |

Every page automatically accesses ambient bindings in its script and markup:
- `me`: The authenticated identity (`Option<Security.Identity>`), or `"public"`.
- `params`: Dynamic route parameters (`Http.Params`).
- `request`: The incoming `Http.Request`.
- `form`: Form-posted parameters (`Http.Params`).
- `locale` and `languages`: Current language and site language list.
- `error`: Form validation refusal message, displayed in `<output role="alert">{error}</output>`.
- `routed`: Whether the site has a page at a path, so a shared layout links only to the pages its site serves.
- `mount`: In a layout, its own address with the names filled in (`/{org}` gives `/acme`), so a layout that another
  site mounts below a path links from there.

A `.vok` page whose subject is gone or is not the person's calls `Pages.answer(props, response)`: the request gets that
answer (a 404, a 403 or a redirect) in place of the page and its layouts.

Both rows show valid `.vhtml` syntax for either entry file. The examples follow each template's style.

| Dialect | Entry file | URL state in `.vhtml` | Table binding in `.vhtml` | Table access in `.vok` endpoints |
| --- | --- | --- | --- | --- |
| **Native Vok** (recommended) | `main.vok` | `let filter = "all" @url;` | `const todos = table<Todo>("id desc");` | `Table.table<Todo>(props.context, "id desc")` |
| **TypeScript** | `app.ts` | `let filter: string = url("all");` | `const todos = table(Todo, "id desc");` | `Table.table<Todo>(props.context, "id desc")` |

In standalone `.vok` API endpoints (`pages/api/*.vok`), `table` is not a keyword and `props.context` has no `.table` method; import `* as Table from "@vok/app/table"` and call `Table.table<Todo>(props.context, "id desc")`.

### Wire `pages/` and `.tables` in `main.vok`

Import `{site}` from `./pages/.routes` and `{tables}` from `./.tables`, then pass them to `Pages.appOn` (SQLite at `data/app.db` or `DATABASE_URL`) or `DbApp.app` (`@vok/db/app` for embedded VokDB):

```vok sketch
import * as Pages from "@vok/app/pages";
import * as Sql from "vok/sql";
import {tables} from "./.tables";
import {site} from "./pages/.routes";

function main(): i64 {
    const store = Sql.open(sys.environment("DATABASE_URL") ?? "data/app.db")!;
    return Pages.appOn(site, tables(), "data", store, undefined).listen(8080);
}
```

### Layouts (`_layout.vhtml`), middleware (`_middleware.vok`), and endpoints

- **Nested layouts (`_layout.vhtml`)**: Place `_layout.vhtml` in `pages/` or a subfolder (or a route group like `pages/(admin)/_layout.vhtml`). Child pages render at `<slot/>` inside every enclosing layout, outermost first. A page's `<title>` sets the document title (falling back to the first `<h1>` when `<title>` is absent), and its `<meta>`/`<link>` tags override outer layouts.
- **Route middleware (`_middleware.vok`)**: Export `before(props: Pages.Props): Option<Http.Response>`. Middleware runs before every page and `.vok` endpoint under its folder (outer folders first) and short-circuits the request when it returns a response such as a redirect or `403`.
- **API endpoints (`pages/api/*.vok`)**: Lower-case `.vok` files inside `pages/` export `handle(props: Pages.Props): Http.Response`. Capitalized `.vok` files (such as `pages/api/Shared.vok`) are helper modules and produce no route.

```vok sketch
// pages/api/[id].vok
import * as Http from "vok/http";
import * as Pages from "@vok/app/pages";

export function handle(props: Pages.Props): Http.Response {
    return Http.json(200, utf8(JSON.stringify({ method: props.request.method, id: props.params.get("id") })));
}
```

### Typed links and query records in `pages/`

Keep query state in the URL with `let q = "" @url`, or build and parse typed query records with `Pages.href(path, query)` (which omits fields matching `none`) and `Pages.queried<T>(query, initial)`:

```html
<script>
import * as Pages from "@vok/app/pages";
type Filter = { q: string; page: i64; };
const state = Pages.queried<Filter>(Http.query(request).valueOr(Http.Params([], [])), { q: "", page: 1 });
</script>
<a href={Pages.href("/notes", { q: state.q, page: state.page + 1 })}>Next page</a>
```

## Compose an app of features

A feature is one value with everything a part of an app brings: its tables, actions, mounts, custom elements, data
upgrades and keepers. `Application.use` installs the tables, adds the rest, and runs each upgrade once (the table
`upgrades` records the ones done):

```vok sketch
const notes: Pages.Feature = {
    name: "notes", shapes: [Model.shape<Note>()], actions: () => [share().any],
    upgrades: [{ id: "notes.titles", run: (app: Pages.Application): Vec<string> throws string => [] }]
};
const app = DbApp.app(site, tables(), "data").use([notes]);
```

An action is declared once (`Model.action`, or `Model.tool` for one whose run throws a reason) and serves pages, the
JSON API and agents alike; its input may be any record, list or option.

## Make layouts and components

Components are `.vhtml` files whose names start with a capital letter (`components/Card.vhtml`, or beside a page).
They are auto-imported by tag name with no `import` statement needed:

```html
<!-- components/Card.vhtml -->
<script>
prop title: string;
prop tone: string = "neutral";
</script>

<section class={`ui-card tone-${tone}`}>
  <header>
    <h2>{title}</h2>
    <slot name="actions"/>
  </header>
  <div><slot/></div>
</section>
```

Call it in any page or layout as `<Card title="Notes"><button slot="actions">New</button><p>Body</p></Card>`:

- Props in braces take typed expressions (`<Counter start={3}/>`). Defaulted props are optional at the call site.
- Named slots (`<slot name="actions"/>`) receive children carrying `slot="actions"`; `<slot/>` receives the rest.
- Lists: `<li each={n of items} key={n.id}>{n.title}</li>`.
- Conditions: `<p if={condition}>…</p>`, then `else-if` and `else` on the next elements.
- A component keeps no state, table, or lifecycle; it runs on the server for each request.
- Text trusted as HTML goes in with `<template html={expr}/>` or `raw(text)` from `vok/html`. Never use it for user input.

## Use Web Components

Use a Web Component when a part of the page needs browser behavior. The `Shadow` component of
`vok/html` writes a declarative shadow root, so the browser builds the shadow DOM from the HTML before scripts run.
Keep meaningful content in light DOM and project it through `<slot/>`:

```html
<!-- components/Counter.vhtml -->
<script>
import {Shadow} from "vok/html";
prop start: i64 = 0;
</script>

<note-counter>
  <Shadow delegatesFocus={false}>
    <button type="button">+1</button> <output>{start}</output> <slot/>
  </Shadow>
  <slot/>
</note-counter>
```

Register an island Web Component once on the shell with `app.enhanceText(tag, script, style)` (or `Server.enhancement(shell, tag, script, style)` on a low-level host):
the kernel loads its module and style only on pages or patches that contain that tag. Pass typed JSON state via
`data-props`, map `CustomEvent`s to server actions via `data-on="event:action"` (optimistic UI with automatic server
rollback on refusal), and mark client-owned subtrees with `data-own` so live morphs preserve them. See
[`examples/apps/islands/main.vok`](https://github.com/vok-sh/vok/blob/main/examples/apps/islands/main.vok).
Browser code can also be Vok: `<script client>` compiles to browser JavaScript or WebAssembly, and a live update replaces it in place.

## Low-level routing below VokApp

When building a proxy or standalone HTTP host below VokApp, compose routes with `Server.routes<C>()` (`.get`, `.post`,
`.put`, `.patch`, `.del`, `.nest`, `.merge`) and finish with `.build(config)`:

```typescript vok
import * as Http from "vok/http";
import * as Server from "@vok/app/server";

type Site = { name: string; };
type Thread = { target: string; page: i64; };

const thread = Server.path<Thread>("GET", "/t/{target}/{page}");

export function buildHost(): Server.Compiled<Site> throws string {
    return Server.routes<Site>()
        .get("/health", (_site, _req, _p) => Http.text(Http.STATUS_OK, "ok"))
        .add(Server.typed<Site, Thread>(thread, (_site, _req, p): Http.Response => {
            return Http.text(Http.STATUS_OK, `${p.target} ${p.page}`);
        }))
        .build({ compress: true, protectOrigin: true });
}
```

- `Server.path<P>(method, pattern)` checks at start-up that the pattern captures match the fields of record `P`, and
  `Server.link(path, params)` builds escaped URLs with compile-time field checking.
- Dispatch incoming requests via `compiled.handle(ctx, request)`, which handles 404, 405 with `Allow`, `HEAD`, compression, and security headers.
