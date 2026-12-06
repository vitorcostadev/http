# HTTP Server in C

A small, modular HTTP server written in C as a learning-oriented proof of
concept. It uses POSIX TCP sockets to accept HTTP requests and serve files from
a local document root.

> **Status:** experimental. This project is intended for learning and local
> development, not for production or exposure to untrusted networks.

## Features

- IPv4 TCP listener on port `8080`, bound to all network interfaces.
- Parses HTTP/1.0 and HTTP/1.1 request lines and headers.
- Serves static files from `./www`; `/` resolves to `/index.html`.
- Maps common file extensions to MIME types and sends `Content-Length`.
- Resolves paths within the document root and rejects directory traversal,
  including paths that resolve outside the root through symbolic links.
- Returns HTTP errors for malformed requests, unsupported methods and versions,
  missing files, and oversized or incomplete POST bodies.
- Includes experimental POST body handling with a 2 MiB size limit.

The server handles one client connection at a time and closes the connection
after responding. POST handling is experimental. A successful POST currently
returns a fixed JSON acknowledgement; it does not persist or otherwise process
the submitted data.

## Requirements

- A POSIX-compatible system (the project uses POSIX sockets).
- GCC.
- `curl` for the optional request examples.

## Build

Build from the project root with Make:

```sh
make
```

This compiles `main.c` and the C files in `src/`, then creates the
`http_server` executable. The `setup` prerequisite creates `www/` and adds
sample `index.html`, `style.css`, and `404.html` files only when they are
missing. Existing files are left untouched.

The server can also be built with the included script:

```sh
./build.sh
```

Or compile it manually:

```sh
gcc -Wall -Wextra -Iinclude main.c src/*.c -o http_server
```

Remove generated build files with:

```sh
make clean
```

Run the local HTTP acceptance tests with:

```sh
make test
```

## Run

Start the server from the project root so the relative `./www` document root
resolves correctly:

```sh
make run
```

Alternatively, run `./http_server` directly after building.

The server listens on port `8080` on all IPv4 interfaces. Stop it with
`Ctrl+C`.

Request the included sample page from another terminal:

```sh
curl -i http://127.0.0.1:8080/
curl -i http://127.0.0.1:8080/index.html
```

Add static files under `www/` and request them by their path. For example,
`www/styles/site.css` is available at `/styles/site.css`.

An example POST request is:

```sh
curl -i -X POST http://127.0.0.1:8080/ \
  -H 'Content-Type: application/json' \
  --data '{"message":"hello"}'
```

POST support is experimental and returns a fixed acknowledgement; see the
scope and security notes before relying on it.

## Project layout

```text
.
├── Makefile
├── build.sh
├── main.c
├── include/
│   ├── file_handler.h
│   ├── http_parser.h
│   ├── http_response.h
│   └── socket_server.h
├── src/
│   ├── file_hander.c
│   ├── http_parser.c
│   ├── http_response.c
│   └── socket_server.c
├── docs/
│   ├── relatories/
│   ├── use_cases/
│   └── user_stories/
└── www/
    └── index.html
```

### Main modules

- `socket_server`: creates, binds, listens on, and accepts TCP sockets.
- `http_parser`: parses request lines and headers and reads POST bodies.
- `file_hander`: resolves file paths and maps extensions to MIME types.
- `http_response`: sends static files, POST acknowledgements, and error
  responses.
- `main.c`: connects the server, parser, file handler, and response modules.

The document root (`./www`), listening port (`8080`), and connection backlog
(`128`) are currently compile-time settings.

## Scope and security

This is a minimal proof of concept, not a complete or hardened HTTP server. It
does not provide TLS/HTTPS, HTTP/2 or HTTP/3, persistent connections, concurrent
client handling, dynamic routes, or application-level POST processing. Do not
use it to serve sensitive data or expose it to the public internet.

## References

- [RFC 9112 — HTTP/1.1](https://www.rfc-editor.org/rfc/rfc9112.html): HTTP/1.1
  message syntax, parsing, connection management, and related security topics.
- [RFC 9110 — HTTP Semantics](https://www.rfc-editor.org/rfc/rfc9110.html):
  shared HTTP semantics, methods, status codes, and fields.
- [`socket(2)` — Linux manual page](https://man7.org/linux/man-pages/man2/socket.2.html):
  the socket system call used to create communication endpoints.
- [GCC — Overall Options](https://gcc.gnu.org/onlinedocs/gcc/Overall-Options.html):
  GCC compilation and output options.
