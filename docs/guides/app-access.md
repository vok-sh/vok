---
description: Sessions and access policies in a VokApp application.
---
# Sessions and access policies

[Build web apps with VokApp](app.md)

## Sign in and sessions in `pages/`

VokApp keeps sessions as rows in the app's database via `Auth`, and enforces table reads and writes through the Gate for the current visitor (`me`). See [Accounts and sign-in](auth.md) for the full account, passkey, OAuth, and team model.

- **Single owner (`.owned`)**: configure one owner who signs in with a password at `/auth/sign-in` (no sign-in mail required):

  ```vok sketch
  const app = Pages.appOn(site, tables(), "data", store, undefined).owned({
      email: "owner@example.com",
      name: "Owner",
      password: sys.environment("APP_PASSWORD")!,
      secret: sys.environment("APP_SESSION_SECRET")!,
      title: "Notes",
      origin: sys.environment("APP_ORIGIN") ?? "http://127.0.0.1:8080"
  });
  ```

- **Multi-user accounts (`.signIn`)**: call `app.signIn({ title, origin, secret, owner, password, mail, providers })` (omit `password` and `mail` for OAuth-only apps) to serve `/auth/sign-in`, `/auth/link`, and `/auth/sign-out`, with each page running as the signed-in principal (or `"public"` when unauthenticated). API Bearer tokens from `Pages.newApiToken` and `Auth.newApiToken` authenticate automatically on every route.
- **Default-deny Gate**: enabling `.owned` or `.signIn` activates default-deny policies on every table. Mark public catalog tables with `@Model.PublicRead` (or `publicRead: true` in TypeScript `schema()`), or grant roles explicitly with `Policy.grant`.

## Protect `pages/` folders with `_middleware.vok`

Add `_middleware.vok` inside any folder (or route group such as `pages/(admin)/_middleware.vok`) to guard every page and `.vok` endpoint under it. Outer middleware runs first and short-circuits when `before(props)` returns `Option.some(response)`:

```typescript vok
// pages/(admin)/_middleware.vok
import * as Http from "vok/http";
import * as Pages from "@vok/app/pages";
import * as Security from "vok/security";

export function before(props: Pages.Props): Option<Http.Response> {
    const redirect = Pages.requireSignIn(props);
    if (redirect !== undefined) { return redirect; }
    const orders: Security.ResourceRef = { space: "app", type: "table", key: "orders" };
    if (!Pages.hasRole(props, orders, Security.Role.manager())) {
        return Http.text(Http.STATUS_FORBIDDEN, "Manager role required.");
    }
    return undefined;
}
```

- `Pages.isSignedIn(props)` checks whether the request has an authenticated user (not `"public"`).
- `Pages.requireSignIn(props)` redirects browsers (`GET`/`HEAD`) to `/auth/sign-in?next=...` and returns `401` to API/POST callers.
- `Pages.hasRole(props, resource, needed)` checks the Gate for `props.context.me` against a `Security.ResourceRef`.
- Inside an individual page or `.vok` endpoint, call `Pages.answer(props, response)` to return `404`, `403`, or a redirect in place of the page and its layouts.

## Low-level policy composition below VokApp

:::status{of="vokapp"}
:::

For standalone HTTP hosts below VokApp, compose routes top-down with `Server.routes<C>()` (`.get`, `.post`, `.put`, `.patch`, `.del`, `.nest`, `.merge`), attach policies once (`.before`, `.wrap`, `.protectOrigin`, `.cors`, `.limit`, `.cached`), and compile with `.build(config)` where `compress` (default `true`), `security` (`Server.SecurityHeaders`), `origin`, and `protectOrigin` apply once at the server edge. Decode inputs with `Http.jsonBody<T>`, `Http.formBody`, and `Http.queryOf`, encode JSON answers with `Http.jsonReply`, and handle requests with `compiled.handle(context, request)`:

```typescript vok
import {Option} from "vok/core";
import * as Http from "vok/http";
import * as Security from "vok/security";
import * as Server from "@vok/app/server";

type Site = { secret: bytes; version: i64; };
type NoteInput = { title: string; };
type Ticket = { sub: string; exp: i64; };

function bearerClaims(site: Site, request: Http.Request, _params: Http.Params): Option<Http.Response> {
    const auth = Http.header(request.headers, "authorization") ?? "";
    if (auth.startsWith("Bearer ")) {
        const claims = Security.verifyClaims<Ticket>(site.secret, auth.byteSlice(7, auth.byteLength));
        if (claims !== undefined && claims!.exp > sys.time()) { return Option.none(); }
    }
    return Option.some(Http.text(Http.STATUS_UNAUTHORIZED, "Sign in first"));
}

export function buildHost(): Server.Compiled<Site> throws string {
    const cache = Server.renderCache<Site>((site) => site.version);
    const publicPages = Server.routes<Site>()
        .get("/", (_site, _req, _p) => Http.text(Http.STATUS_OK, "home"))
        .get("/login", (_site, _req, _p) => Http.text(Http.STATUS_OK, "sign in"))
        .cached(cache, 60, ["pages"]);
    const api = Server.routes<Site>()
        .get("/search", (_site, req, _p) => {
            const q = Http.queryOf(req);
            return Http.jsonReply({ query: q.get("q") });
        })
        .post("/notes", (_site, req, _p) => {
            try {
                const body = Http.jsonBody<NoteInput>(req);
                return Http.jsonReply({ title: body.title }, Http.STATUS_CREATED);
            } catch (err: Http.Response) {
                return err;
            }
        })
        .cors({ origin: "*", methods: "GET, POST, OPTIONS" });
    const account = Server.routes<Site>()
        .get("/account", (_site, _req, _p) => Http.text(Http.STATUS_OK, "account"))
        .post("/settings", (_site, req, _p) => {
            try {
                const form = Http.formBody(req);
                return Http.text(Http.STATUS_OK, form.get("theme"));
            } catch (err: Http.Response) {
                return err;
            }
        })
        .before(bearerClaims)
        .protectOrigin();
    return Server.routes<Site>()
        .merge(publicPages)
        .nest("/api", api)
        .merge(account)
        .wrap((site, req, params, next) => {
            const res = next(site, req, params);
            return Http.Response(res.status, res.headers.concat([Http.Header("x-app", "1")]), res.body);
        })
        .build({ compress: true, security: { denyFrame: true } });
}
```

A GET handler that throws a `Model.Rejection` with status 401 sends a browser to `/login` through `Server.respond`.
For typed API tickets or short-lived claim payloads, use `Security.signClaims<T>(key, claims)` and `Security.verifyClaims<T>(key, token)` from `vok/security`.
For rate limiting, see [Limit requests from one client](#limit-requests-from-one-client).

## Limit requests from one client

`.limit(max, windowMs, proxies)` answers `429 Too Many Requests` with `Retry-After` to a client
that makes more than `max` requests within `windowMs` milliseconds. Other clients are not affected:

```typescript vok
import * as Http from "vok/http";
import * as Server from "@vok/app/server";

type Site = { name: string; };

export function routes(): Server.Routes<Site> {
    return Server.routes<Site>()
        .get("/", (_site, _req, _p) => Http.text(Http.STATUS_OK, "home"))
        .get("/search", (_site, _req, _p) => Http.text(Http.STATUS_OK, "results"))
        .limit(600, 60000, ["203.0.113.1"]);
}
```

To limit a whole server, make a limiter once with `Http.limiter(limit, windowMs, proxies)` from `vok/http` and call
`limiter.admits(request)` at the start of the handler. It gives `Option.some(response)` for a client over its limit.
The counts live in memory. To keep them over a restart, save `limiter.counted(wallMs, atLeast)` (the clients with at least `atLeast` requests in the window) and give them back with `limiter.restore(counts, wallMs)` at start.

- The client is the address of the socket. The server puts it in the request header
  `x-peer-address` (`Http.PEER_HEADER`) and removes a header with that name that the client sent.
- Behind a reverse proxy, every request comes from the proxy. List its address in `proxies`. For a connection
  from a listed proxy, the client is the last value of `X-Forwarded-For`: the proxy added it. The values before it
  are what the client wrote, and they can be forged. A client that is not a listed proxy cannot choose
  its address with this header.
- Visitor counts (`Serving.record`, the views and likes of Social) take the proxies from `Serving.proxies` or `Social.Config.proxies`, else
  from the environment variable `PROXIES` (addresses, separated by commas). An app that names none and receives
  `X-Forwarded-For` says so once in its log.
- A refused request is not counted. A client that is quiet for one window is forgotten.
- The counts are in the memory of the process. A restart resets them.
