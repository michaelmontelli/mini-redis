#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include "store.h"
#include "connection.h"
#include "server.h"

#define REDIS_PORT 6379       // Redis's default port
#define LISTEN_BACKLOG 16     // max completed connections queued awaiting accept()

typedef enum {
    MODE_REPL,
    MODE_THREAD,
    MODE_UNKNOWN
} server_mode;

static server_mode parse_mode(const char *s) {
    if (strcmp(s, "repl")   == 0) return MODE_REPL;
    if (strcmp(s, "thread") == 0) return MODE_THREAD;
    return MODE_UNKNOWN;
}

int main(int argc, char **argv) {
    server_mode mode = MODE_THREAD; // default
    const char *mode_str = NULL;    // only set if --mode= is given (for the error message)
    for (int i = 1; i < argc; i++) {
        if (strncmp(argv[i], "--mode=", 7) == 0) {
            mode_str = argv[i] + 7;
            mode = parse_mode(mode_str);
        }
    }
    if (mode == MODE_UNKNOWN) {
        fprintf(stderr, "unknown mode '%s' (supported: repl, thread)\n", mode_str);
        return 1;
    }

    if (store_init() != 0) {
        fprintf(stderr, "failed to create map\n");
        return 1;
    }

    signal(SIGPIPE, SIG_IGN); // writing to a closed connection should fail, not kill us. SIG_IGN = signal ignore

    if (mode == MODE_REPL) {
        serve_connection(STDIN_FILENO, STDOUT_FILENO);
    } else {
        int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
        if (listen_fd == -1) {
            perror("socket");
            return 1;
        }

        int yes = 1;
        setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)); // SO stands for Socket Option, SOL Socket Option Level

        struct sockaddr_in addr; // specific struct for internet, `in`, implementation of generic struct sockaddr
        memset(&addr, 0, sizeof addr); // Memset to zero to ensure fields that aren't set are 0
        addr.sin_family = AF_INET;
        addr.sin_port   = htons(REDIS_PORT); // short in C is 2 bytes
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // Loopback is special address that always means "this machine", 127.0.0.1 — localhost ONLY
        if (bind(listen_fd, (struct sockaddr *)&addr, sizeof addr) == -1) {
            perror("bind");
            return 1;
        }
        if (listen(listen_fd, LISTEN_BACKLOG) == -1) {  // backlog = queue depth for pending connections
            perror("listen");
            return 1;
        }

        run_server_threaded(listen_fd); // MODE_THREAD — the only server mode for now
        close(listen_fd);
    }

    store_destroy();

    return 0;
}

