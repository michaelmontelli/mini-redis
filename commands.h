#ifndef COMMANDS_H
#define COMMANDS_H

/* Command dispatch: map a parsed command name + args to a handler that operates
 * on the store and writes its reply to out_fd. */

void command_dispatch(int out_fd, const char *name, const char *arg1, const char *arg2);

#endif /* COMMANDS_H */
