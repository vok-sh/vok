---
description: Run one VokApp on the web, inside a terminal TUI, or in a native desktop window.
---
# Desktop windows and terminal UIs

One VokApp `pages/` application can serve over HTTP on the web, run inside a terminal emulator (`--terminal`), or render in a pure native OS window without Electron or GTK/Qt dependencies.

## One app, three front ends (`@vok/app/host`)

`@vok/app/host` serves a `Pages.Application` over a private per-run Unix socket (`Host.run`) instead of opening a public TCP port when presenting inside a local front end, or over TCP with `Host.serve`:

```typescript vok
import * as Pages from "@vok/app/pages";
import * as Host from "@vok/app/host";
import * as Tui from "@vok/app/tui";

export function startApp(app: Pages.Application): i64 {
    return Host.serve(app, "my-app", 8080, (site: Host.Site): i64 => Tui.show(site));
}
```

Command-line flags handled automatically by `Host.serve`:

| Flag | Behavior |
| --- | --- |
| `--port N` | Serve HTTP on TCP port `N` (default passed to `Host.serve`; `PORT` env var overrides). |
| `--terminal` | Open an internal Unix socket and attach `@vok/app/tui` instead of opening a TCP port. |
| `--help`, `-h` | Print usage and exit cleanly. |

## Terminal TUI (`@vok/app/tui`)

In `--terminal` mode, `@vok/app/tui` (`Tui.show(site)`) runs the built-in browser layout engine against a character-cell grid (`vok/graphics` `Cells`, `gridFonts`) and sends synchronized terminal frames over `vok/terminal` `Screen`:

- **Grid media queries:** Style terminal-specific layouts with CSS `@media (grid)` rules alongside normal responsive CSS.
- **Unicode & box drawing:** Handles double-width East Asian/CJK glyphs and emoji grapheme clusters via `vok/unicode`, and converts CSS `border-radius` borders to rounded Unicode box characters (`╭`, `╰`, `│`).
- **Interactive & live:** Forwards raw keyboard sequences, mouse clicks, wheel scroll, bracketed paste, light/dark `COLORFGBG` hints, and live `/_s` DOM updates.
- **Pictures:** Automatically negotiates Kitty graphics, Sixel, or half-block fallbacks (`VOK_IMAGES=kitty|sixel|blocks`).

> [!NOTE]
> `@vok/app/tui` depends on `@vok/browser` and `@vok/vm`. In an installed CLI, ensure the optional `@vok/vm` component is installed (`vok component add vm`) when compiling TUI entry points.

## Pure native desktop windows (`vok/window` and `@vok/app/window`)

For native graphical windows without webview bloat or external GUI toolkits:

- **Low-level window surface (`vok/window`):** `Win.open(envFn, title, appId, width, height)` selects the native OS backend directly in pure Vok code:
  - **Linux / VokOS:** Wayland (`libwayland` or `vok/wayland` wire socket) with X11 (`PutImage`) fallback.
  - **Windows:** Win32 (`SetDIBitsToDevice`) on a dedicated message thread.
  - **macOS:** Cocoa / AppKit on the main thread.
  - Provides shared software pixel canvases (`canvas()` / `present()`), `vok/webgpu` surfaces, clipboard copy/paste, IME composition (`COMPOSE` / `COMMIT`), XDG portal light/dark color scheme tracking (`Win.followScheme`), and relative pointer capture (`capture()`) for 3D games.
  - On headless Linux systems without `DISPLAY`, `WAYLAND_DISPLAY`, or `WAYLAND_SOCKET`, `Win.open` throws a clean error (`cannot reach the desktop at ...`) rather than crashing.
- **Multi-process browser window host (`@vok/app/window`):** Renders live `.vhtml` pages inside a layered `Host` window where each view runs in an isolated renderer child process (`vok://<name>/`).

```typescript vok
import * as Win from "vok/window";

function openMainWindow(): void throws string {
    const win = Win.open((name): Option<string> => sys.environment(name), "Vok App", "dev.example.vokapp", 960, 640);
    // Draw into win.canvas(), call win.present(), and read input via win.next(16).
    console.log(`opened ${win.title()}`);
}
```

## Desktop installation, services, and tray (`@vok/app/desktop`)

`@vok/app/desktop` ships self-contained desktop integration generators under `./desktop/install.vok` (`installDesktop`, `uninstallDesktop`, `linuxDesktopEntry`, `linuxAutostartEntry`, `linuxSystemdUnit`, `macInfoPlist`, `macLaunchAgentPlist`, `createWindowsStartMenuShortcut`, `writeWindowsRegistryEntries`) and cross-platform tray modules without shell scripts or platform-specific packaging boilerplate.
