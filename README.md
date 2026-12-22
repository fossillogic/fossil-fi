# **Fossil Fi Library by Fossil Logic**

**Fossil Fi** (Friendly Interface) is a lightweight, portable, independent text user interface (TUI) library written in pure C with zero external dependencies. It provides a modern, curses-like experience with the visual appearance and composition model of 2D graphics (layers, canvases, widgets, layouts).

The long-term goal of this library is to fully own all terminal UI, styling, cursor, screen, window, widget, event, and canvas functionality so that those concerns can be removed from `fossil-io`.

## Key Features

1. **Cross-Platform Compatibility** — Consistent terminal behaviour on Windows, macOS, and Linux (ANSI + platform fallbacks).
2. **Zero External Dependencies** — Pure C core; no ncurses, termbox, or other TUI libraries required.
3. **Modular Sub-libraries** — Clean separation of terminal, screen, style, event, window, widget, layout, and canvas concerns.
4. **C + C++ Dual API** — Full C API plus a thin, modern C++ class wrapper for every sub-library (`fossil::fi::*`).
5. **2D Graphics Feel** — Double-buffered screen, canvas primitives, layered windows, and composition that feel closer to a simple 2D UI toolkit than classic curses.
6. **User-Friendly Modern Interface** — High-level widgets, menus, dialogs, and progress indicators on top of a solid low-level terminal abstraction.
7. **Meson-Only Build** — Simple, modern Meson build system matching the rest of the Fossil Logic family.
8. **Migration Path** — Explicit design to absorb the TUI-related pieces currently living inside `fossil-io` (clear screen, cursor, colours, attributes, simple menus, progress bars, etc.).

## ***Prerequisites***

To get started, ensure you have the following installed:

- **Meson Build System**: If you don’t have Meson `1.10.0` or newer installed, follow the installation instructions on the official [Meson website](https://mesonbuild.com/Getting-meson.html).

### Adding Dependency

#### Adding via Meson Git Wrap

To add a git-wrap, place a `.wrap` file in `subprojects` with the Git repo URL and revision, then use `dependency('fossil-fi')` in `meson.build` so Meson can fetch and build it automatically.

#### Integrate the Dependency:

Add the `fossil-fi.wrap` file in your `subprojects` directory and include the following content:

```ini
[wrap-git]
url = https://github.com/fossillogic/fossil-fi.git
revision = v1.0.1

[provide]
dependency_names = fossil-fi
```

**Note**: For the best experience, always use the latest releases. Visit the [releases](https://github.com/fossillogic/fossil-fi/releases) page for the latest versions.

## Configure Options

Fossil FI offers configurable options to tailor the build process to your needs:

- **Running Tests**: To enable testing, configure the build with `-Dwith_test=enabled`.

Example:

```sh
meson setup builddir -Dwith_test=enabled
```

### Tests Double as Samples

The project is designed so that **test cases serve two purposes**:

- ✅ **Unit Tests** – validate the framework’s correctness.  
- 📖 **Usage Samples** – demonstrate how to use these libraries through test cases.  

This approach keeps the codebase compact and avoids redundant “hello world” style examples.  
Instead, the same code that proves correctness also teaches usage.  

This mirrors the **Meson build system** itself, which tests its own functionality by using Meson to test Meson.  
In the same way, Fossil Logic validates itself by demonstrating real-world usage in its own tests via Fossil Test.  

```bash
meson test -C builddir -v
```

Running the test suite gives you both verification and practical examples you can learn from.

## Contributing and Support

For contributions, issue reporting, or support, please open an issue on the project repository or visit the [Fossil Logic Docs](https://fossillogic.com/docs) for more information. Your feedback and contributions are appreciated.
