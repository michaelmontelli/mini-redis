#ifndef CONNECTION_H
#define CONNECTION_H

/* Per-connection serve loop: read requests from in_fd, write replies to out_fd,
 * until EOF or an unrecoverable error. Frames the wire protocol and hands each
 * parsed request to the command layer. */
void serve_connection(int in_fd, int out_fd);

#endif /* CONNECTION_H */
