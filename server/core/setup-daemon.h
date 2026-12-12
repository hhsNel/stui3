#ifndef SERVER_CORE_SETUP_DAEMON_H
#define SERVER_CORE_SETUP_DAEMON_H

extern int ctty_fd;

void become_daemon();
void set_ctty();

#endif

