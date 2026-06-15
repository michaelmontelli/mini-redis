#ifndef SERVER_H
#define SERVER_H

/* Concurrency models. Each takes an already-bound, listening socket and serves
 * connections accepted from it. They run until the process exits. */

void run_server_threaded(int listen_fd); // one detached thread per connection

#endif /* SERVER_H */
