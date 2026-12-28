# Lua Plugin API reference site

Sources for the published *PrusaSlicer Lua API Reference*: a static HTML site plus a zip of
Lua stubs for IDE autocompletion. The site is built by the `slic3r-lua-docs` CMake target.

## Pipeline

1. **Stubs.** C++ sources registered with `add_target_to_lua_docs()` are scanned for
   `//-` (raw Lua) and `//--` (EmmyLua annotation) comments; `//--@file name.lua` switches the
   output file (`cmake/modules/ExtractLuaDocs.cmake`). Output: `<build>/lua_stubs/`.
2. **Markdown.** `emmylua_doc_cli` turns the stubs into a mkdocs project, using the templates in
   `templates/` (they override the tool's built-in ones of the same name) and merging in the
   hand-written pages via `--mixin`.
3. **HTML.** `mkdocs build --strict` with the Material theme.

Steps 2–3 and the packaging are in `cmake/modules/BuildLuaDocsSite.cmake`.

| Source | Ends up as |
|---|---|
| `doc/Plugin_API.md` | *Getting started* page (logo inserted below the title) |
| `pages/02-Configuring_IDE.md.in` | *Configuring IDE* page (`@LUA_DOCS_STUBS_ZIP@` is replaced) |
| `templates/index_template.tl`, `templates/mkdocs_template.tl` | home page, nav and theme |
| `package/README.md` | `README.md` at the root of the site |
| `resources/icons/PrusaSlicer.svg` | logo |

## Building

Tools (not part of `deps/`; only this target needs them):

- `emmylua_doc_cli`, from the
  [emmylua-analyzer-rust releases](https://github.com/EmmyLuaLs/emmylua-analyzer-rust/releases)
  (tested with 0.25.1);
- `mkdocs` with `mkdocs-material`: `pip install -r doc/lua_api/requirements.txt`.

Both are looked up on `PATH` at configure time, or pass them explicitly:

```bash
cmake -B <build> -DEMMYLUA_DOC_CLI_EXECUTABLE=/path/to/emmylua_doc_cli -DMKDOCS_EXECUTABLE=/path/to/mkdocs
cmake --build <build> --target slic3r-lua-docs
```

If a tool is missing, configuring still succeeds but building the target fails with a message.

Output in `<build>/lua_docs/`, versioned with `SLIC3R_VERSION`:

- `PrusaSlicer-LuaApiReference-<version>/`: the site, including
  `prusa-slicer-lua-api-stubs-<version>.zip`;
- `PrusaSlicer-LuaApiReference-<version>.zip`: the site directory, ready to distribute.

To preview, run `python3 -m http.server` in the site directory and open http://localhost:8000/.
