# Known Issues

I ran a solo security/robustness audit on this repo before publishing it as a portfolio piece. 
This is what I found, what I fixed, and what I left in its original state.

> **TL;DR:** fixed a server-crashing bug (uncaught exception on missing
> `Host` header), a CGI response-framing bug that caused ~30s browser hangs,
> hardcoded credentials, and a few smaller things — full diffs in the commit
> history. Everything below is what's still open, and why.

Things I left alone mostly fall into one category: fixing them properly means redesigning a subsystem, not patching a bug. I'd rather be upfront about that than pretend a two-line patch would cover it.

## The big one: config is global, not per-route

Right now, methods, redirects, document roots, CGI-by-extension — all of it is either a global config key or a hardcoded check in C++. The DELETE guard checks `path.find("medias")` directly in `HttpResponse.cpp`. The CGI dispatcher switches on file extension in `HandleCGI.cpp`. None of that comes from the config file.

A real version of this would have `server`/`location` blocks like nginx, a `Route` struct, and path-prefix matching, so route behavior lives in the config instead of the source.

Didn't touch it. This is a rewrite of the config parser and the routing logic, not a fix — new nested format, new data structures, new matching. Not a cleanup-pass thing.

## Not everything goes through epoll, and CGI pays for it

The server runs on a single thread, and everything is supposed to go through one `epoll` loop — that loop is the only thing standing between "the server is free" and "the server is busy." Two things bypass it:

CGI execution is the main one. The code itself is fine — it pipes to the script, waits for the output, reads it back, that's the normal way to read from a pipe. The problem is that a blocking `write`/`read`/`waitpid` on a single-threaded server means the whole thread waits, and since that one thread serves every client, everyone else waits too. A slow script freezes the entire server, even for someone just loading a static page. Fixing this means registering the CGI pipes in the same `epoll` instance the sockets use, and tracking per connection whether it's mid-CGI — a shared change across the CGI code and the event loop core, not a local patch.

The other case is smaller: a `recv(..., MSG_PEEK)` call in `acceptClient` (`HttpServer.cpp`), used to detect plain HTTP hitting a TLS port so the server can answer with a redirect instead of failing the handshake silently. It runs right after `accept()`, before that socket is even registered with `epoll` — so it's reading from a file descriptor the event loop doesn't know about yet. Fixing it means moving that check to run after the socket is in `epoll`, which changes how the TLS handshake and redirect logic are sequenced.

Left both — fixing either means changing how CGI and the TLS layer talk to the event loop, not just editing the function that has the bug.

## Chunked request bodies aren't handled

`HttpRequest.cpp` decides a request is done as soon as it sees `\r\n\r\n`. It never checks `Content-Length`, and there's no support for `Transfer-Encoding: chunked`. Every form and upload in this repo sends `Content-Length` implicitly, since that's what browsers do by default, so this path never actually gets exercised — but a client that sent a chunked body would get a corrupted request.

Fixing it means tracking how much body is still expected across multiple `recv()` calls, instead of assuming one read gets the whole request. Left it.

## DELETE traversal protection is incidental, not designed

The DELETE handler checks `path.find("medias") != npos`. On its own that's just a substring check, trivially bypassable. What actually protects it is `normalizePath()`, which breaks any path segment starting with a non-alphanumeric character, so `..` (or its percent-encoded form) never survives. Checked it myself:

```bash
curl -X DELETE "http://localhost:8080/medias/%2e%2e%2f%2e%2e%2fetc%2fpasswd"
curl -X DELETE "http://localhost:8080/medias/..%2f..%2fetc%2fpasswd"
```

Both return 404, nothing outside `/medias` gets touched.

I didn't add a dedicated check, because this works — but it's protected by accident, not by design. `normalizePath()` exists for URL routing, not as a security control, and `handleDELETE` has no validation of its own. If `normalizePath()` ever changes (say, to support filenames with dots), this reopens without anyone noticing.

## The login "auth" isn't real auth, and you can prove it

`validatePath()` checks `cookie.find("PHPSESSID") != npos`, with no validation of the value itself, because the C++ server has no concept of what a PHP session actually is. `Cookie: x=PHPSESSID` passes just as well as a real one.

There's a more interesting version of the same problem: `login.php` calls `session_start()`, which sets the cookie, before it checks the submitted credentials. So a failed login still gets a valid-looking session cookie, and the guard accepts it. You can walk through this yourself: type the wrong password on `/login.html`, get the 401, then go straight to `/upload.html`. You're in.

Not fixing this — it's a demo login built to show CGI execution and cookie handling working, not a real auth system. Making it real would mean the C++ server tracking PHP session state, which is outside what this is actually meant to demonstrate.

## No cap on how big a request buffer can grow

`MAX_REQUEST_SIZE` only sizes a single `recv()` call. `read_buffer` (a `std::string` in `HttpServer.cpp`) keeps growing until it finds `\r\n\r\n`, with no ceiling on the total. A client that sends its headers a few bytes at a time, slowly, and never sends the terminator, grows that buffer forever.

Fixing it means tracking the accumulated size across calls and returning 413 past some threshold — a small feature, not a one-line fix. No normal client hits this path, so it's left as-is.

## Smaller stuff, worth knowing but not fixing

**GET with a query string is broken.** `HttpRequest.cpp` never splits the `?` off the path, so `GET /cgi-bin/script_py/process.py?firstname=X` looks for a file on disk literally named `process.py?firstname=X`, and replies with 404. This doesn't affect anything in this repo — `form.html` uses POST, and `process.py` reads the name from the request body, not a query string — but if you try GET with a query string by hand, it's broken.

**PHP and Python CGI output isn't handled the same way.** PHP-CGI emits a `Status:` line that `HandleCGI.cpp` looks for and converts into an HTTP status line. `process.py` doesn't follow that convention — its raw stdout becomes the response body as-is, so the output isn't strictly valid HTML. Works fine for the demo, just inconsistent if you go reading the code.

**`upload.py` and `process.py` use `import cgi`, removed in Python 3.13.** On a host running Python 3.13 or newer, both scripts fail with `ModuleNotFoundError`. This doesn't crash the server — `waitpid` catches the failure and returns a proper 500 — but the upload and form demos won't work. Check `python3 --version` before demoing this outside the Docker setup, since the image pins a version that still has the module.

**Colored logs aren't stripped when writing to a file.** With `LOG_FILES=true`, `std::clog` output — ANSI color codes included — goes straight into `access.log`. Fine to read in a terminal, noisy if opened in a text editor or piped into `grep`. The color-coding itself is consistent (cyan/green/yellow/plain for `clog`); what's missing is a check for whether the output stream is actually a terminal before adding color.

## macOS

Doesn't build there — it's built around `epoll`, which is Linux-only. That's on purpose, not something I missed. Use the Docker setup either way.