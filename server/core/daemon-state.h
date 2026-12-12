#ifndef SERVER_CORE_DAEMON_STATE_H
#define SERVER_CORE_DAEMON_STATE_H

#include <poll.h>

enum fd_type {
	FD_FREE = -1,
	FD_INCOMING_UNIX,
	FD_INCOMING_TCP,
	FD_INCOMING_UDP,
	FD_CLIENT,
	FD_MODULE_REGISTERED,
};

struct server_daemon {
	struct pollfd *pfds;
	enum fd_type *fd_types;
	void **fd_args;
	unsigned int num_fds, cap_fds;
};

struct daemon_arg_callback {
	void (*cb)(unsigned int id);
};

extern struct server_daemon stui3_daemon;

int init_daemon();
int daemon_add_fd(int fd, short events, enum fd_type type, void *arg);
void daemon_rm_fd(unsigned int id);

#endif

