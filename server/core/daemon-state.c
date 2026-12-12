#include "daemon-state.h"

#include "stui3.h"

#include <stdlib.h>

struct server_daemon stui3_daemon;

int
init_daemon() {
	stui3_daemon.num_fds = 0;
	stui3_daemon.cap_fds = 16;

	stui3_daemon.pfds = malloc(stui3_daemon.cap_fds * sizeof(struct pollfd));
	if(! stui3_daemon.pfds) {
		return -STUI3_EUPSTM;
	}
	stui3_daemon.fd_types = malloc(stui3_daemon.cap_fds * sizeof(enum fd_type));
	if(! stui3_daemon.fd_types) {
		free(stui3_daemon.pfds);
		return -STUI3_EUPSTM;
	}
	stui3_daemon.fd_args = malloc(stui3_daemon.cap_fds * sizeof(void *));
	if(! stui3_daemon.fd_args) {
		free(stui3_daemon.pfds);
		free(stui3_daemon.fd_types);
		return -STUI3_EUPSTM;
	}

	return 0;
}

int
daemon_add_fd(int fd, short events, enum fd_type type, void *arg) {
	unsigned int i;
	struct pollfd *new_pfds;
	enum fd_type *new_types;
	void **new_args;

	for(i = 0; i < stui3_daemon.num_fds; ++i) {
		if(stui3_daemon.fd_types[i] == FD_FREE) {
			stui3_daemon.pfds[i].fd = fd;
			stui3_daemon.pfds[i].events = events;
			stui3_daemon.fd_types[i] = type;
			stui3_daemon.fd_args[i] = arg;
			return i;
		}
	}

	if(stui3_daemon.num_fds == stui3_daemon.cap_fds) {
		new_pfds = realloc(stui3_daemon.pfds, 2*stui3_daemon.cap_fds * sizeof(struct pollfd));
		if(! new_pfds) {
			return -STUI3_EUPSTM;
		}
		stui3_daemon.pfds = new_pfds;
		new_types = realloc(stui3_daemon.fd_types, 2*stui3_daemon.cap_fds * sizeof(enum fd_type));
		if(! new_types) {
			return -STUI3_EUPSTM;
		}
		stui3_daemon.fd_types = new_types;
		new_args = realloc(stui3_daemon.fd_args, 2*stui3_daemon.cap_fds * sizeof(void *));
		if(! new_args) {
			return -STUI3_EUPSTM;
		}
		stui3_daemon.fd_args = new_args;
		stui3_daemon.cap_fds *= 2;
	}

	stui3_daemon.pfds[stui3_daemon.num_fds].fd = fd;
	stui3_daemon.pfds[stui3_daemon.num_fds].events = events;
	stui3_daemon.fd_types[stui3_daemon.num_fds] = type;
	stui3_daemon.fd_args[stui3_daemon.num_fds] = arg;

	return stui3_daemon.num_fds++;
}

void
daemon_rm_fd(unsigned int id) {
	stui3_daemon.fd_types[id] = FD_FREE;
	stui3_daemon.pfds[id].fd = -1;
}

