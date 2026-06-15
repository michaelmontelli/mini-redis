#include <stdio.h>      // perror
#include <unistd.h>     // close
#include <pthread.h>
#include <stdint.h>     // intptr_t
#include <sys/socket.h> // accept
#include "connection.h"
#include "server.h"

/* One detached thread per connection: serve it, then close the fd. */
static void *request_thread(void *arg) {
    int fd = (int)(intptr_t)arg;
    serve_connection(fd, fd);
    close(fd);
    return NULL;
}

void run_server_threaded(int listen_fd) {
    for (;;) {
        int client_fd = accept(listen_fd, NULL, NULL); // NULLs: we don't need the peer address
        if (client_fd == -1) {
            perror("accept");
            continue;
        }

        pthread_t t;
        if (pthread_create(&t, NULL, request_thread, (void *)(intptr_t)client_fd) != 0) {
            close(client_fd);
            continue;
        }
        pthread_detach(t); // fire and forget, let the OS reclaim the thread
    }
}
