---
title: Social & Community
description: Add likes, threaded comments, configurable view counts, user profiles, community spaces, and follow timelines with @vok/app Social.
---
# Social & Community

`@vok/app` provides a unified, target-polymorphic `Social` module backed by VokDB (`@vok/model/data`). Every interaction attaches to an opaque target URI or key (such as `/blog/hello`, `post:{id}`, or `comment:{id}`), so the same engine works across Git-file documentation, DB blog posts, SNS short notes, and application records.

## Installing tables

Call `Social.install(db)` (and `Content.install(db)` for SNS feeds) once at startup, or include `Social.shapes()` in your app's schema list:

- `social_profiles` — user handles (`@name`), display names, HTTPS avatars, bios, and websites
- `social_comments` — 1-level threaded comments with edit timestamps, soft deletes, per-comment likes, and `actor` (`"human"` | `"agent"` | `"support"`) provenance
- `social_reactions` — per-actor toggle reactions (`"like"` or custom reaction kinds)
- `social_counts` — O(1) aggregate likes, comments, and view counts per target
- `social_views` — privacy-preserving daily view statistics (no cookies or PII)
- `social_spaces` & `social_space_members` — public, members-only, and private communities/channels (`/@handle`)
- `social_follows` — follow relationships (`user:{id}`, `space:{id}`, `tag:{name}`)

## Configurable view counts

View tracking filters known bots/crawlers, deduplicates visits in a configurable window without cookies or PII, and separates tracking from public display via `Social.ViewConfig`:

```typescript vok
import {Social} from "@vok/app";

function main(): void {
    const always = Social.viewsAlways();        // track and always show publicly
    const threshold = Social.viewsThreshold(50); // track and show once >= 50 views
    const priv = Social.viewsPrivate();         // track for analytics/sorting, hide publicly
    const disabled = Social.viewsDisabled();    // disable tracking completely
    console.log(`${always.display} ${threshold.minDisplay} ${priv.display} ${disabled.enabled}`);
}
```

## Embedding the `<vok-social>` component

Register the progressive enhancement on your `Server.Shell` and place `<Web.SocialWidget .../>` in your layout:

```typescript vok
import {Social} from "@vok/app";
import * as Server from "@vok/app/server";

function main(): void {
    let shell = Server.shell("en", [], "");
    shell = Server.enhancement(shell, "vok-social", utf8(Social.SCRIPT), utf8(Social.STYLE), true);
    console.log(shell.version);
}
```

```html
<Web.SocialWidget
    target={view.entry.path}
    title={view.entry.title}
    signedIn={view.person !== undefined}
    parts="bar,comments,views"
    loginUrl="/login"
/>
```

## HTTP endpoints

Mount the built-in handlers under `/api/social`:

- `GET /api/social?target=/blog/post&view=1` — returns likes, optional `viewsDisplay`, threaded comments, and sign-in state
- `POST /api/social/like` / `/api/social/react` — toggle a reaction
- `POST /api/social/view` — record a view ping
- `POST /api/social/comment`, `/comment/edit`, `/comment/delete`, `/comment/like`
- `POST /api/social/follow`, `GET /api/social/following`
- `GET/POST /api/social/spaces`, `POST /api/social/spaces/{handle}/join`, `/leave`
- `GET/POST /api/social/feed` — global, space, tag, or personalized `?following=1` SNS feed
- `GET/POST /api/social/profile` — read or update public profile metadata
