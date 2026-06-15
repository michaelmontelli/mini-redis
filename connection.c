#include <string.h>   // memchr, memmove, strtok_r
#include <unistd.h>   // read, ssize_t
#include <errno.h>    // errno, EINTR
#include "commands.h"
#include "connection.h"

#define DELIMS " \t\r\n" // token separators for a command line
#define CONN_BUF_CAPACITY 4096

/* Read commands from in_fd, write replies to out_fd, until EOF or error.
 * buf/len are local, so every call frames its own stream independently */
void serve_connection(int in_fd, int out_fd) {
    char buf[CONN_BUF_CAPACITY];
    size_t len = 0;
    for (;;) {
        ssize_t nbytes = read(in_fd, buf + len, sizeof(buf) - len);
        if (nbytes == 0) break; // EOF
        if (nbytes == -1) {
            if (errno == EINTR) continue; // interrupted by a signal: retry
            break;                        // unrecoverable error
        }
        len += nbytes;

        // drain every complete line currently in the buffer
        char *nl;
        while ((nl = memchr(buf, '\n', len)) != NULL) {
            *nl = '\0'; // terminate the line at the newline

            // tokenize the line in place and dispatch it
            char *rest;
            char *cmd  = strtok_r(buf, DELIMS, &rest);
            char *arg1 = strtok_r(NULL, DELIMS, &rest);
            char *arg2 = strtok_r(NULL, DELIMS, &rest);
            if (cmd != NULL) command_dispatch(out_fd, cmd, arg1, arg2);

            size_t consumed = (nl - buf) + 1; // include the '\n'

            // Not strcpy, since we don't care about null-termination here
            // Not memcpy, since the memory regions overlap and memcpy has additional optimization that requires non-overlap
            // Memcpy would have undefined behavior
            memmove(buf, buf + consumed, len - consumed);
            len -= consumed;
        }

        if (len == sizeof(buf)) break; // line longer than the buffer (stdin: unrecoverable)
    }
}
