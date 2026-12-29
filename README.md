# networking

TCP networking in C++17 with POSIX sockets.

| Folder | What it contains |
|---|---|
| [cmake-server-client](cmake-server-client) | A TCP server and an interactive client that exchange length-prefixed messages |
| [cmake-server-client/helper](cmake-server-client/helper) | A tool that prints the IPv4 addresses of a host name |

## What it covers

- Creating, binding, listening on and connecting sockets
- Name lookup with `getaddrinfo`
- Marking where each message ends in a TCP stream
- Closing sockets automatically through class destructors

See the [server and client README](cmake-server-client/README.md) to build and run them. The helper is a single file:

```bash
g++ -std=c++17 cmake-server-client/helper/showiphostname.cpp -o showiphostname
./showiphostname localhost
```

## Author

Created and maintained by [Pradumn Sanodiya](https://github.com/psanodiya94).
