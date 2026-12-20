---
description: Live views and responses in a VokApp application.
---
# Live views and responses

[Build web apps with VokApp](app.md)

## Live views in `pages/`

:::status{of="vokapp"}
:::

A VokApp `pages/` view renders complete HTML on the server and follows the table rows it reads. When a row commits, the server sends keyed DOM patches over `/_s` for only the changed elements, keeping typed text, focus, and scroll position:

- **No hydration**: a link is a normal `<a href>`, and a form is a normal `<form>`. Pages work without JavaScript, and the kernel only opens a live watch when a browser runs scripts.
- **Automatic table tracking**: `const todos = table<Todo>("id desc");` registers the page's queries (`rows()`, `where(...)`, `count(...)`). The compiler wraps each table-reading region (`<!--g:ID-->`) so only changed regions or keyed `each` rows re-render and morph.
- **Page state**: declare state in `<script>` with `let filter = "all" @url;` (URL query), `let tab = "a" @local;` (browser storage), or `let theme = "light" @cookie;` (cookie read on the server).
- **Rich client boundaries**: when part of a page needs client-owned state or drag-and-drop, use a Web Component ([Use Web Components](app-routing.md#use-web-components)) or `data-own`.

See [Data access live changes](data-access.md#live-changes) for SQL change feeds and their limitations.

## Pictures and fonts

A picture or a font is a file of the program: `import {bytes as heroBytes} from "./hero.jpg";`.
`Web.Assets.picture` makes its variants once, at start: a WebP for each width you list that is
no wider than the picture (a PNG when it is transparent). `Web.Assets.font` takes a WOFF2 face.
`Server.media` serves them under their content's names, for a year.
Every page then preloads the fonts and links their faces, with `font-display: swap`.

```vok sketch
const hero = Web.Assets.picture(heroBytes, [480, 960, 1600])!;
const inter = Web.Assets.font("Inter", "100 900", "normal", interBytes)!;
const shell = Server.media(Server.shell("en", handlers, style), [hero], [inter]);
// In a page (`import {Picture} from "@vok/app"`): the browser takes the file that `sizes` and the screen need.
<Picture picture={hero} alt="The dashboard" sizes="(min-width: 60rem) 50vw, 100vw" eager={true}/>
```

The `<img>` has the picture's width and height, so the page does not move as it loads.
It loads when it nears the view; `eager` loads the first picture a person sees at once.

## Stream responses and static files below VokApp

In a VokApp `pages/` app, use `app.mount(m)` when a route needs to stream unbounded request or response bodies beside your pages. Below VokApp, a `Server.routes<C>()...build(config)` host can serve static files via `Http.file` or stream progressive responses via `Http.progressive` (`Http.serve` accepts handlers returning `Http.Response` or `Http.ReplyPlan`; a buffered response becomes a plan with `.plan()`):

```typescript vok
import * as Http from "vok/http";
import * as Task from "vok/task";
import * as Server from "@vok/app/server";

type Host = { root: string; };

function main(): i64 {
    const app = Server.routes<Host>()
        .get("/static/*path", (host: Host, request: Http.Request, params: Http.Params): Http.Response => {
            const dir = sys.directory(host.root)!;
            const response = Http.file(dir, request, params.get("path"), sys.time());
            dir.dispose();
            return Http.withHeader(response, "cache-control", "public, max-age=3600");
        })
        .build({ compress: true })!;
    const listener = sys.listen("127.0.0.1", 61103)!;
    Http.serve(listener, (request: Http.Request): Http.ReplyPlan => {
        if (Http.pathOf(request) === "/clock") {
            return Http.progressive((exchange: mut Http.Exchange): bool throws Http.HttpError => {
                exchange.respond(200, [Http.Header("content-type", "text/html; charset=utf-8")], Http.UNKNOWN_LENGTH);
                exchange.write(<p>Loading…</p>.markup);
                for (const n of range(1, 4)) {
                    Task.sleep(500);
                    exchange.write(<p>Tick {n}</p>.markup);
                }
                return exchange.finish();
            });
        }
        return app.handle({ root: "public" }, request).plan();
    })!;
    return 0;
}
```

- Make all decisions that change status or headers before `exchange.respond`, and call `exchange.finish()` at the end.
- `Http.file(dir, request, path, nowMs)` sets `ETag`, `Last-Modified`, conditional `304 Not Modified`, `HEAD`, and byte ranges, and refuses `..` traversal or symlinks (`400`). `Http.asset` gives a file a content-hashed path for long-lived caching.

## Build static pages

`Server.prerender(answer, paths, dir)` asks `answer` for each path with a `GET`, as a browser does,
and writes the answers to `dir`. The same routes and the same HTML writer make the pages. Run it when you deploy:

```typescript vok
import * as Http from "vok/http";
import * as Server from "@vok/app/server";

/** The function that your server passes to `Http.serve`. */
function handle(request: Http.Request): Http.Response { return Http.text(Http.STATUS_OK, "a page"); }

function main(): void {
    sys.files()!.makeDirectories("public")!;
    const written = Server.prerender(handle, ["/", "/about", "/blog/first", "/feed.xml"], sys.directory("public")!)!;
    console.log(`${written.length} files`);
}
```

- `/about` becomes `about/index.html` and `/` becomes `index.html`. A path with a file extension keeps its name.
- A path that does not answer `200` stops the build with the path and the status in the error. A page that is
  missing never goes to production by chance.
- Serve the folder with `Http.file`: no route handler runs and no context is needed.
- Only static pages belong here. A page that depends on the person who asks (the session, the query) is
  served by its route.

## Scaling live views and feed polling

- **Embedded VokDB watches**: VokDB tracks live queries over its WAL journal (`maxWatches = 1024`, `leaseMs = 60000`) and deduplicates identical live queries per principal/tenant, so thousands of visitors viewing the same catalog or flash-sale query share a single underlying watch slot while keeping independent cursor positions.
- **SQLite / PostgreSQL `feed` polling**: On SQL stores without an embedded VokDB engine, `Relay` wakes same-worker subscribers immediately on commit and polls `SELECT min/max(position) FROM feed` every 25 ms only while at least one subscriber is connected (`_waiting > 0`). For high fan-out across multiple workers or write-heavy workloads, switch to embedded VokDB (`@vok/db/app`) or keep live-watched tables focused on high-signal rows rather than high-frequency audit logs.
