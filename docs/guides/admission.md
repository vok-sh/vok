---
title: Admission
description: Decide who may make an account in your app, with a policy, invitations, a confirmed waiting list and an operator's page.
---
# Admission

`Admission` of `@vok/app` decides who may enter an app. It has a policy, invitations and a waiting list. It stands behind
[entry by email](auth.md#entry-by-email), so the address, the person check, the mail and its limits are those of `Auth`.
Every way to make an account passes one gate: the mail, a password, a provider and a team's single sign-on.

## Add it to an app

Install the tables with `db.install(Admission.shapes())`. The app gives its name, its words and its functions, and
`Admission.guard` puts the admission in front of an `Auth.Site`. This is a complete site. Save it as
`main.vok`, start it with `OPERATOR_KEY="a long secret" vok run main.vok`, and open
<http://127.0.0.1:8080/auth/sign-in>. The mails are printed, not sent. The operator's page is at `/operator`:

```vok
import * as Http from "vok/http";
import * as Mail from "vok/mail";
import {escaped} from "vok/html";
import {Admission, Auth, Data} from "@vok/app";
import * as Server from "@vok/app/server";

type Ctx = { db: Data.Db; };
const ORIGIN = "http://127.0.0.1:8080";
const SECRET = b"replace this with 32 random bytes";

/** Sends a mail. This one prints it, so that you can open its link. */
function post(_c: Ctx, m: Mail.Message): bool { console.log(`mail to ${m.to}: ${m.subject}\n${m.text}`); return true; }

function main(): void {
    const db = Data.open("sqlite:club.db")!;
    Auth.install(db)!;
    db.install(Admission.shapes())!;
    const shell = Server.shell("en", [], "");
    const admission: Admission.Admission<Ctx> = {
        name: "Club", pitch: "A place for members.", origin: ORIGIN, secret: SECRET,
        policy: Admission.BY_INVITATION, codes: "CL", topics: [], home: "/app", proxies: [],
        gifts: { first: 3, more: 2, most: 7 },
        db: (c) => c.db, post,
        page: (_c, request, title, body, status) => ({ ...Server.page(request, shell, title, body.markup, "no-store"), status }),
        waits: (_c, _w) => {},
        operator: { path: "/operator", key: process.env.OPERATOR_KEY ?? "", acted: (_c, _act, _subject) => {} }
    };
    const site: Auth.Site<Ctx> = {
        prefix: "/auth", home: "/app", origin: ORIGIN, title: "Club", password: true, secret: SECRET, proxies: [],
        db: (c) => c.db, shell: (_c) => shell,
        mail: (c, to, link, _purpose) => post(c, Mail.message(to, "Your link", link))
    };
    const guarded = Admission.guard(site, admission, (c: Ctx, l: Auth.Letter): bool => post(c, Mail.message(l.to, `Your code is ${l.code}`, l.link)));
    // The page behind the sign-in. Who is not signed in goes to the sign-in page.
    const inside: Http.Route<Server.Handle<Ctx>> = { method: "GET", pattern: "/app", target: { run: (c, request, _params) => {
        const person = Auth.current(c.db, request, sys.time()).valueOr(undefined);
        if (!person) { return Http.redirect(303, "/auth/sign-in"); }
        return Server.page(request, shell, "Club", utf8(`<h1>Hello ${escaped(person.email)}</h1>`), "no-store");
    } } };
    const routes = Http.router(Auth.routes(guarded).concat(Admission.routes(admission)).concat([inside]))!;
    void Http.serve(Server.bind(8080)!, (r: Http.Request) => Server.serve(routes, { db }, r))!;
}
```

In an app that has its own pages, `send` and `render` are the app's functions, and `base` is its `Auth.Site`:

```ts
const admission: Admission.Admission<Ctx> = {
    name: "Club", pitch: "A place for members.", origin: "https://club.example", secret,
    policy: Admission.BY_INVITATION, codes: "CL", topics: [{ id: "phone", title: "Club for phones" }],
    db: (c) => c.db, post: (c, message) => send(c, message),
    page: (c, request, title, body, status) => render(c, request, title, body, status),
    operator: { path: "/operator", key: operatorKey, acted: (c, act, subject) => audit(c, act, subject) },
};
const site = Admission.guard(base, admission, (c, letter) => send(c, codeMail(letter)));
const routes = Auth.routes(site).concat(Admission.routes(admission));
```

## The policy

`Admission.OPEN` lets everyone make an account, `Admission.BY_INVITATION` a person with an invitation or an approval, and
`Admission.CLOSED` nobody new. The operator changes it on the page, and the new value holds at the next request. People who
have an account always sign in.

## Invitations

One kind of record serves a member's code, a link for many people (`uses`) and an invitation for one address (`email`).
An invitation can end (`expires`) and can be withdrawn. A code has 60 random bits, and ten wrong codes stop a client for 15
minutes.

- `/invite/CODE` says who invites, and to what. `giver(db, invitation)` gives that name as it is today, or "" when the giver has
  no name: the page then says "You are invited to Club". The browser keeps the code, so the person types it nowhere.
- `/invite` takes a code that a person types. A used, old, withdrawn or unknown one says so and offers the list.
- The use, the account and the claim are one transaction. When two people take the last use at the same time, one gets the
  account. When the account is not made, the use is not taken.
- With `gifts`, a new member gets invitations to give, and more when all are used.

An invitation to a team ([teams](auth.md#teams-and-roles)) is another record. It gives a role in a team that exists, and it
makes no account.

Two functions of the app join invitations to something else, such as an order:

- `owed(db, email)` gives the invitation that an address has a right to. Its owner gets the account at once, without the link and
  without the list. `Admission.codeFrom(rule, secret)` gives the same code each time, so one order makes one invitation.
- `holds(db, invitation)` says whether what stands behind an invitation is still true. A refund then closes the uses that are left,
  and takes no account away.

`CLOSED` refuses these people too, so an app that sells accounts does not close.

## The waiting list

An address joins the list after its owner confirmed it, once for each mailbox and topic. `topics` names the other things
that people wait for. The states are `unconfirmed`, `waiting`, `invited`, `joined` and `left`. An `unconfirmed` entry is one
that an app brought from an older list: it is not approved, and it gets no mail.

- An approval makes an invitation for that address and mails it once.
- The page after joining and the invitation mail have a link to leave the list. The person can also delete the entry there.
- `Admission.erase(db, email, person)` deletes what is kept of a person, in every table and for each spelling of the mailbox
  (`Auth.mailbox`: dots and a `+tag` at Gmail, a `+tag` at Outlook, Hotmail and Live). Call it when an account is deleted.
- `sooner` is a line for a person who does not want to wait, such as one who can buy a license. It stands on the page of the list
  and on the sign-in, while the policy is `BY_INVITATION`.
- `erased` tells the app that a person or the operator deleted an entry, so the app deletes its own copies.
- No page tells how many people wait, or a place in the list.

## The operator's page

`operator` serves one page at its `path`. The key opens it for 8 hours, and a program can send the key as a Bearer token.
The page sets the policy, searches the list, approves one person or the next ones, makes and withdraws invitations, and
shows where people come from. `acted` gets each act for the app's own record.

The page also shows the steps of the entry for 14 days: the check shown, passed and refused, the service down, mails sent
and codes used. They are numbers, without addresses. `Auth.Site.counted` gives an app the same steps.
