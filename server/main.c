#include "core/setup-daemon.h"
#include "symbols/symbol-table.h"
#include "core/logf.h"
#include "serve/handle-client.h"
#include "util.h"
#include "core/daemon-state.h"

#define STUI3_NO_CONTENT_BUFFERS
#include "stui3.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include <errno.h>
#include <sys/un.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>

static int run_server(sigset_t *orig_mask);
static void handle_term_sig(int sig);
static int accept_tcp(int fd);
static int accept_udp(int fd);
static int accept_unix(int fd);
static int nonblock_socket(int fd);

static volatile sig_atomic_t running = 1;

char *unix_sock_path = NULL;
char *tcp_sock_port = NULL;
char *udp_sock_port = NULL;
int daemonize = 0;

int main(int argc, char **argv) {
	unsigned int i;
	int ret;
	int unix_socket_fd;
	int tcp_socket_fd;
	int udp_socket_fd;
	struct sockaddr_un unix_socket_address;
	struct sockaddr_in ip_socket_address;
	struct sigaction sa;
	sigset_t block_mask, orig_mask;
	int one;

	for(i = 1; i < (unsigned int)argc; ++i) {
#define ARG(STR) (strcmp(argv[i], STR) == 0)
#define ARG_CHECK do { if(i + 1 >= (unsigned int)argc) {fprintf(stderr, "Expected another argument after %s\n", argv[i]); exit(1); } } while(0);
		if(argv[i][0] != '-') {
			fprintf(stderr, "Expected a flag, got: %s\n", argv[i]);
			exit(1);
		} else if(ARG("-v") || ARG("--version")) {
			printf("stui3 server\nABI version: %d\n", (int)ABI_VERSION);
			exit(0);
		} else if(ARG("-h") || ARG("--help")) {
			printf("%s [options...]\n", argv[0]);
			printf("Options:\n");
			printf("\t%-48s %s\n", "-v | --version", "Display version information");
			printf("\t%-48s %s\n", "-h | --help", "Display this information");
			printf("\t%-48s %s\n", "-U <PATH> | -usock <PATH> | --unix-socket <PATH>", "Set the socket path to <PATH>");
			printf("\t%-48s %s\n", "-t <PORT> | -tcp <PORT> | --tcp-port <PORT>", "Set the TCP port to <PATH>. Disable TCP if 0");
			printf("\t%-48s %s\n", "-u <PORT> | -udp <PORT> | --udp-port <PORT>", "Set the UDP port to <PATH>. Disable TCP if 0");
			printf("\t%-48s %s\n", "-d | -daemon | --daemonize", "Daemonize (default: fg/no-daemonize)");
			printf("\t%-48s %s\n", "-D | -fg | --no-daemonize", "Don't daemonize (default: fg/no-daemonize)");
			exit(0);
		} else if(ARG("-U") || ARG("-usock") || ARG("--unix-socket")) {
			ARG_CHECK;
			unix_sock_path = argv[++i];
		} else if(ARG("-t") || ARG("-tcp") || ARG("--tcp-port")) {
			ARG_CHECK;
			tcp_sock_port = argv[++i];
		} else if(ARG("-u") || ARG("-udp") || ARG("--udp-port")) {
			ARG_CHECK;
			udp_sock_port = argv[++i];
		} else if(ARG("-d") || ARG("-bg") || ARG("--daemonize")) {
			daemonize = 1;
		} else if(ARG("-D") || ARG("-fg") || ARG("--no-daemonize")) {
			daemonize = 0;
		} else {
			fprintf(stderr, "Unknown option: %s\n", argv[i]);
			exit(1);
		}
#undef ARG
	}

	set_ctty();
	if(daemonize) {
		become_daemon();
	}

	if((ret = init_symbols()) < 0) exit(ret);

	if(! unix_sock_path) unix_sock_path = "/tmp/stui3.sock";
	if(! tcp_sock_port) tcp_sock_port = STR(PROTOCOL_TCP_PORT);
	if(! udp_sock_port) udp_sock_port = STR(PROTOCOL_UDP_PORT);

	logf_stdout("stui3 server starting up...\n");
	logf_stdout("The socket path is: %s\n", unix_sock_path);
	logf_stdout("The TCP port is: %s\n", tcp_sock_port);
	logf_stdout("The UDP port is: %s\n", udp_sock_port);

	sa.sa_handler = handle_term_sig;
	sa.sa_flags = 0;
	if(sigemptyset(&sa.sa_mask) < 0) {
		logf_stderr("Could not sigemptyset sa.sa_mask: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
		ret = 1;
		goto shutdown_symbols;
	}
	if(sigaction(SIGTERM, &sa, NULL) < 0) {
		logf_stderr("Could not sigaction SIGTERM: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
		ret = 1;
		goto shutdown_symbols;
	}
	if(sigaction(SIGINT, &sa, NULL) < 0) {
		logf_stderr("Could not sigaction SIGINT: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
		ret = 1;
		goto shutdown_symbols;
	}
	logf_stdout("Signal handling started successfully\n");
	if(sigemptyset(&block_mask) < 0) {
		logf_stderr("Could not sigemptyset block_mask: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
		ret = 1;
		goto shutdown_symbols;
	}
	if(sigaddset(&block_mask, SIGTERM) < 0) {
		logf_stderr("Could not sigaddset SIGTERM: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
		ret = 1;
		goto shutdown_symbols;
	}
	if(sigaddset(&block_mask, SIGINT) < 0) {
		logf_stderr("Could not sigaddset SIGINT: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
		ret = 1;
		goto shutdown_symbols;
	}
	if(sigprocmask(SIG_BLOCK, &block_mask, &orig_mask) != 0) {
		logf_stderr("Could not sigprocmask: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
		ret = 1;
		goto shutdown_symbols;
	}
	logf_stdout("Signals ignored apart from ppoll\n");

	if(access(unix_sock_path, F_OK) == 0) {
		logf_stderr("Socket path already exists: %s\n", unix_sock_path);
		ret = 1;
		goto shutdown_symbols;
	}

	unix_socket_fd = socket(AF_UNIX, SOCK_STREAM, 0);
	if(unix_socket_fd < 0) {
		logf_stderr("Could not open a unix socket: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
		ret = 1;
		goto shutdown_symbols;
	}
	logf_stdout("Opened a unix socket (fd: %d)\n", unix_socket_fd);

	memset(&unix_socket_address, 0, sizeof(struct sockaddr_un));
	unix_socket_address.sun_family = AF_UNIX;
	strncpy(unix_socket_address.sun_path, unix_sock_path, sizeof(unix_socket_address.sun_path) - 1);
	if(bind(unix_socket_fd, (struct sockaddr *)&unix_socket_address, sizeof(unix_socket_address)) < 0) {
		logf_stderr("Could not bind: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
		ret = 1;
		goto shutdown_socket;
	}
	logf_stdout("Bound unix socket to path %s\n", unix_sock_path);

	if(listen(unix_socket_fd, SOMAXCONN) < 0) {
		logf_stderr("Could not listen to socket: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
		ret = 1;
		goto shutdown_socket;
	}
	if(nonblock_socket(unix_socket_fd) < 0) {
		logf_stderr("Could not nonblock unix_socket_fd: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
		ret = 1;
		goto shutdown_symbols;
	}

	ret = atoi(tcp_sock_port);
	if(ret) {
		tcp_socket_fd = socket(AF_INET, SOCK_STREAM, 0);
		if(tcp_socket_fd < 0) {
			logf_stderr("Could not open a TCP socket: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
			ret = 1;
			goto shutdown_symbols;
		}
		logf_stdout("Opened a TCP socket (fd: %d)\n", tcp_socket_fd);

		memset(&ip_socket_address, 0, sizeof(struct sockaddr_in));
		ip_socket_address.sin_family = AF_INET;
		ip_socket_address.sin_port = htons(ret);
		ip_socket_address.sin_addr.s_addr = INADDR_ANY;
		if(bind(tcp_socket_fd, (struct sockaddr *)&ip_socket_address, sizeof(ip_socket_address)) < 0) {
			logf_stderr("Could not bind: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
			ret = 1;
			goto shutdown_socket;
		}
		logf_stdout("Bound TCP socket to port %d\n", (int)ret);
		if(listen(tcp_socket_fd, SOMAXCONN) < 0) {
			logf_stderr("Could not listen to socket: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
			ret = 1;
			goto shutdown_socket;
		}
		if(nonblock_socket(tcp_socket_fd) < 0) {
			logf_stderr("Could not nonblock tcp_socket_fd: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
			ret = 1;
			goto shutdown_symbols;
		}
	} else {
		tcp_socket_fd = -1;
		logf_stdout("Not using TCP socket (port: %s)\n", tcp_sock_port);
	}

	ret = atoi(udp_sock_port);
	if(ret) {
		udp_socket_fd = socket(AF_INET, SOCK_DGRAM, 0);
		if(udp_socket_fd < 0) {
			logf_stderr("Could not open a UDP socket: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
			ret = 1;
			goto shutdown_symbols;
		}
		logf_stdout("Opened a UDP socket (fd: %d)\n", udp_socket_fd);

		memset(&ip_socket_address, 0, sizeof(struct sockaddr_in));
		ip_socket_address.sin_family = AF_INET;
		ip_socket_address.sin_port = htons(ret);
		ip_socket_address.sin_addr.s_addr = INADDR_ANY;
		if(bind(udp_socket_fd, (struct sockaddr *)&ip_socket_address, sizeof(ip_socket_address)) < 0) {
			logf_stderr("Could not bind: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
			ret = 1;
			goto shutdown_socket;
		}
		one = 1;
		if(setsockopt(udp_socket_fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one)) < 0) {
			close(udp_socket_fd);
			return -1;
		}
		if(setsockopt(udp_socket_fd, SOL_SOCKET, SO_REUSEPORT, &one, sizeof(one)) < 0) {
			close(udp_socket_fd);
			return -1;
		}
		if(nonblock_socket(udp_socket_fd) < 0) {
			logf_stderr("Could not nonblock udp_socket_fd: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
			ret = 1;
			goto shutdown_symbols;
		}
		logf_stdout("Bound UDP socket to port %d\n", (int)ret);
	} else {
		udp_socket_fd = -1;
		logf_stdout("Not using UDP socket (port: %s)\n", udp_sock_port);
	}

	if(init_daemon() < 0) {
		logf_stderr("Could not init the daemon: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
		ret = 1;
		goto shutdown_socket;
	}
	logf_stdout("Daemon initialized\n");

	if(daemon_add_fd(unix_socket_fd, POLLIN, FD_INCOMING_UNIX, NULL) < 0) {
		logf_stderr("Couldn't add unix socket file descriptor to daemon: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
		ret = 1;
		goto shutdown_socket;
	}
	if(tcp_socket_fd >= 0 && daemon_add_fd(tcp_socket_fd, POLLIN, FD_INCOMING_TCP, NULL) < 0) {
		logf_stderr("Couldn't add TCP socket file descriptor to daemon: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
		ret = 1;
		goto shutdown_socket;
	}
	if(udp_socket_fd >= 0 && daemon_add_fd(udp_socket_fd, POLLIN, FD_INCOMING_UDP, NULL) < 0) {
		logf_stderr("Couldn't add UDP socket file descriptor to daemon: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
		ret = 1;
		goto shutdown_socket;
	}

	ret = run_server(&orig_mask);

shutdown_socket:
	logf_stdout("Shutting down the socket\n");
	unlink(unix_sock_path);
	close(unix_socket_fd);
	if(tcp_socket_fd >= 0) close(tcp_socket_fd);
	if(udp_socket_fd >= 0) close(udp_socket_fd);

shutdown_symbols:
	logf_stdout("Shutting down symbol resolution\n");
	shutdown_symbols();
	return ret;
}

static int
run_server(sigset_t *orig_mask) {
	unsigned int i;
	int peer_fd;
	int ret;
	struct client_context *c_ctx;

	while(running) {
		if(ppoll(stui3_daemon.pfds, stui3_daemon.num_fds, NULL, orig_mask) > 0) {
			for(i = 0; i < stui3_daemon.num_fds; ++i) {
				if(! stui3_daemon.pfds[i].revents) continue;
				switch(stui3_daemon.fd_types[i]) {
#define CONNECT_PEER_FD \
	if(peer_fd < 0) { \
		logf_stderr("Could not accept peer_fd: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno)); \
		break; \
	} \
	c_ctx = malloc(sizeof(struct client_context)); \
	if(! c_ctx) { \
		logf_stderr("Could not malloc client_context: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno)); \
		close(peer_fd); \
		break; \
	} \
	init_client_context(peer_fd, c_ctx); \
	if(daemon_add_fd(peer_fd, POLLIN, FD_CLIENT, c_ctx) < 0) { \
		logf_stderr("Could not add peer_fd: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno)); \
		close(peer_fd); \
		break; \
	} \
	if(nonblock_socket(peer_fd) < 0) { \
		logf_stderr("Could not nonblock peer_fd: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno)); \
		close(peer_fd); \
		break; \
	}
				case FD_INCOMING_UNIX:
					if(! (stui3_daemon.pfds[i].revents & POLLIN)) break;
					peer_fd = accept_unix(stui3_daemon.pfds[i].fd);
					CONNECT_PEER_FD;
					break;
				case FD_INCOMING_TCP:
					if(! (stui3_daemon.pfds[i].revents & POLLIN)) break;
					peer_fd = accept_tcp(stui3_daemon.pfds[i].fd);
					CONNECT_PEER_FD;
					break;
				case FD_INCOMING_UDP:
					if(! (stui3_daemon.pfds[i].revents & POLLIN)) break;
					peer_fd = accept_udp(stui3_daemon.pfds[i].fd);
					CONNECT_PEER_FD;
					break;
#undef CONNECT_PEER_FD
				case FD_CLIENT:
					if(! (stui3_daemon.pfds[i].revents & (POLLIN | POLLOUT))) break;
					ret = handle_client(stui3_daemon.fd_args[i]);
					if(ret < 0) {
						logf_stderr("Error while handling client: %s (%s)\n", strerrordesc_np(errno), strerrorname_np(errno));
						daemon_rm_fd(i);
					}
					if(ret == 0) {
						logf_stdout("Closing client connection\n");
						daemon_rm_fd(i);
					}
					break;
				case FD_MODULE_REGISTERED:
					((struct daemon_arg_callback *)stui3_daemon.fd_args[i])->cb(i);
					break;
				case FD_FREE:
					break;
				}
			}
		}
	}

	return 0;
}

static void
handle_term_sig(int sig) {
	(void)sig;
	running = 0;
}

static int
accept_tcp(int fd) {
	int peer_fd;
	int one;

	peer_fd = accept4(fd, NULL, NULL, SOCK_CLOEXEC);
	if(peer_fd < 0) {
		return peer_fd;
	}
	one = 1;
	if(setsockopt(peer_fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one)) < 0) {
		close(peer_fd);
		return -1;
	}
	logf_stdout("Accepting a connection over a tcp socket\n");
	return peer_fd;
}

static int
accept_udp(int fd) {
	struct sockaddr_storage peer, local;
	socklen_t peer_sz, local_sz;
	int peer_fd;
	int one;

	peer_sz = sizeof(peer);
	if(recvfrom(fd, NULL, 0, MSG_PEEK, (struct sockaddr *)&peer, &peer_sz) < 0) {
		return -1;
	}
	local_sz = sizeof(local);
	if(getsockname(fd, (struct sockaddr *)&local, &local_sz) < 0) {
		return -1;
	}

	peer_fd = socket(local.ss_family, SOCK_DGRAM | SOCK_CLOEXEC, 0);
	if(peer_fd < 0) {
		return peer_fd;
	}

	one = 1;
	if(setsockopt(peer_fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one)) < 0) {
		close(peer_fd);
		return -1;
	}
	if(setsockopt(peer_fd, SOL_SOCKET, SO_REUSEPORT, &one, sizeof(one)) < 0) {
		close(peer_fd);
		return -1;
	}
	if(bind(peer_fd, (struct sockaddr *)&local, local_sz) < 0) {
		close(peer_fd);
		return -1;
	}
	if(connect(peer_fd, (struct sockaddr *)&peer, peer_sz) < 0) {
		close(peer_fd);
		return -1;
	}
	
	logf_stdout("Accepting a connection over a udp socket\n");
	return peer_fd;
}

static int
accept_unix(int fd) {
	int peer_fd;

	peer_fd = accept4(fd, NULL, NULL, SOCK_CLOEXEC);
	if(peer_fd >= 0) {
		logf_stdout("Accepting a connection over a unix socket\n");
	}
	return peer_fd;
}

static int
nonblock_socket(int fd) {
	int ret;

	ret = fcntl(fd, F_GETFL, 0);
	if(ret < 0) {
		logf_stderr("Could not F_GETFL socket %d: %s (%s)\n", fd, strerrordesc_np(errno), strerrorname_np(errno));
		return -STUI3_EUPSTM;
	}
	if(fcntl(fd, F_SETFL, ret | O_NONBLOCK) < 0) {
		logf_stderr("Could not F_SETFL socket %d: %s (%s)\n", fd, strerrordesc_np(errno), strerrorname_np(errno));
		return -STUI3_EUPSTM;
	}

	return 0;
}

