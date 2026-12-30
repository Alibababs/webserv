# Webserv

An HTTP/1.1 server written from scratch in C++98, inspired by NGINX. One process handles every connection with a single `epoll` loop, without threads or external libraries.

## Features

- `GET`, `POST` and `DELETE`
- Static files, custom error pages and directory listing
- File creation with `POST`, including chunked request bodies
- CGI scripts in Python and PHP
- Several servers in one configuration file, selected by port and then by `server_name`
- Allowed methods, index files and redirections for each location
- Request body size limit
- 5-second timeout: a stuck CGI script gets a `408` and does not block other clients

## Build and run

You need Linux, `make` and a C++ compiler. CGI scripts also need `python3` and `php-cgi`.

```bash
git clone https://github.com/Alibababs/webserv.git
cd webserv
make
./webserv default.conf
```

Then open <http://127.0.0.1:8080>. Without an argument, the server loads `./default.conf`. Press `Ctrl+C` to stop it.

## Try it

```bash
# Read a page
curl -i http://127.0.0.1:8080/

# Create a file, read it, delete it
curl -i -X POST -H "Content-Type: text/plain" --data "hello" http://127.0.0.1:8080/note.txt
curl -i http://127.0.0.1:8080/note.txt
curl -i -X DELETE http://127.0.0.1:8080/note.txt

# Run a CGI script
curl -i -X POST --data "name=42" http://127.0.0.1:8080/cgi-bin/post_test.py

# List a directory
curl -i http://127.0.0.1:8080/dirlisting
```

## Configuration

```nginx
server {
    host 127.0.0.1;
    port 8080;
    server_name myservername.com;
    root ./www;
    client_max_body_size 100;
    error_page 404 ./errors/error_404.html;
    cgi_handler .py /usr/bin/python3;

    location / {
        index index.html;
        methods GET POST DELETE;
        redirection /gettest /get.html;
    }

    location /dirlisting {
        autoindex on;
        methods GET;
    }
}
```

**Server**

| Directive | Meaning |
| --- | --- |
| `port` | Port to listen on, on all network interfaces |
| `host` | Server name given to CGI scripts |
| `server_name` | Chooses the server when several share a port |
| `root` | Folder that holds the files |
| `client_max_body_size` | Largest accepted body, in bytes |
| `error_page` | Page to return for a status code |
| `cgi_handler` | Interpreter to use for a file extension |

**Location**

| Directive | Meaning |
| --- | --- |
| `index` | Files to try when the path is a directory |
| `methods` | Allowed methods. Without it, every method gets a `405` |
| `autoindex` | `on` lists the directory when it has no index file |
| `redirection` | Serves another path, without sending a `3xx` response |

## How it works

1. The configuration file is parsed, and each server opens a non-blocking listening socket.
2. All sockets are registered in one `epoll` instance.
3. Incoming data is stored for each client until the request is complete.
4. The request is parsed and matched to a server, then to the longest matching location.
5. Static requests are answered directly. For CGI, the server forks a child process and adds its output pipe to the same `epoll` loop, so other clients are still served while the script runs.

| Path | Content |
| --- | --- |
| `srcs/WebServer.cpp` | Event loop, connections and timeouts |
| `srcs/Epoll.cpp` | Wrapper around `epoll` |
| `srcs/parsing/` | Configuration and request parsing |
| `srcs/Response.cpp` | Methods, error pages and directory listing |
| `srcs/CGIProcess.cpp` | CGI environment, processes and pipes |

## Load test

`GET /` on a Linux machine with 2 vCPUs, using siege 4.0.7 for 30 seconds:

```bash
siege -b -c 100 -t 30S http://127.0.0.1:8080/
```

| Concurrent clients | Requests | Availability | Requests per second |
| --- | --- | --- | --- |
| 50 | 548,466 | 100 % | 18,655 |
| 100 | 559,786 | 100 % | 18,672 |
