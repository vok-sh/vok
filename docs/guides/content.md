---
title: Content & Blog CMS
description: Build documentation sites, editorial blogs, and hybrid Git + VokDB CMS applications with @vok/app Content.
---
# Content & Blog CMS

`@vok/app` includes a unified content engine (`Content`) that powers documentation sites, marketing pages, blogs, and database-backed CMS applications from one composable model.

## Quick start

Scaffold a complete single-binary blog and CMS starter:

```sh
vok init my-blog --template blog
cd my-blog
vok run main.vok
```

This starts a hybrid blog serving `/blog`, `/blog/_edit`, `/rss.xml`, `/atom.xml`, `/feed.json`, `/llms.txt`, `/sitemap.xml`, `/search`, and `/api/social/*`.

## Three orthogonal sources

Every collection produces the same typed `Content.Entry` records regardless of where its entries live:

| Source | When to use | Database required |
| --- | --- | --- |
| `{ kind: "files", root: "docs" }` | Documentation, changelogs, Git-reviewed pages | No |
| `{ kind: "db", db, folder: "blog" }` | Browser-edited blogs, CMS pages, agent-drafted posts | Yes (`Content.install(db)`) |
| `{ kind: "hybrid", root: "blog", db }` | Git-authored posts alongside VokDB-authored posts (DB overrides matching slugs) | Yes (`Content.install(db)`) |

## Standard frontmatter and editorial metadata

Use `Content.PageMeta` or `Content.ArticleMeta` (via `Content.pages(...)`, `Content.docs(...)`, `Content.blog(...)`) to unlock typed frontmatter:

```markdown
---
title: Shipping a native compiler
description: Engineering notes from our first production release.
date: 2026-12-21
updated: 2026-12-23
author: Ada Lovelace
authorUrl: https://example.com/ada
tags: compiler systems engineering
series: Foundations
---
```

`Content.load` normalizes `author`, `publishedDate`, `updatedDate`, `readingMinutes` (Latin and CJK aware), `tags`, `series`, and `cover` onto every `Content.Entry`.

## Automatic syndication, SEO, and agent endpoints

- **Syndication**: `Content.rssReply`, `Content.atomReply`, and `Content.jsonFeedReply` serve RSS 2.0, Atom 1.0, and JSON Feed 1.1 with ETag caching.
- **SEO & Social Cards**: `Content.headFor(loaded, entry, Content.defaultFeedLinks(name))` generates canonical URLs, OpenGraph (`og:type=article`, `article:published_time`, `article:author`, `article:tag`), Twitter Cards, alternate feed links, and `BlogPosting` / `TechArticle` / `WebPage` JSON-LD.
- **Agent-native reads & writes**: Every page exposes `{path}.md`, supports `Accept: text/markdown` negotiation, appears in `/llms.txt` and `/llms-full.txt`, and exposes `Content.dbShapes()` (`content_items`, `content_revisions`) as standard `@Model.Table` shapes for VokApp Admin and `/_tools` MCP workflows.
- **Built-in UI components**: Render editorial bylines with `<Web.ArticleHeader .../>` and chronological tag-filtered post indices with `<Web.PostList .../>`.

## Browser CMS editor

Any `db` or `hybrid` collection automatically supports `/_edit` and `/_edit/{slug}` via `Content.editPatterns(col)` and `Content.edit(live, shell, name, req, access)`. Drafts use optimistic concurrency (`version`), record revision history in `content_revisions`, validate Markdown and frontmatter before review, and atomically reload the live site on publish. A save or a review of a published or scheduled page does not change what readers see: the new text is a revision until a manager publishes it.

## Zero-build live reload

Use `Content.fingerprint(dirs, paths, db)` and `Content.sync(live, stamp, last)` to detect added, edited, or deleted `.md` files (using stat metadata) as well as external VokDB `content_items` publishes. Calling `Content.sync` on a background interval reloads routes, search indices, feeds, and sitemaps atomically without rebuilding or restarting the server.
