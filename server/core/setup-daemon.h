#ifndef SERVER_CORE_SETUP_DAEMON_H
#define SERVER_CORE_SETUP_DAEMON_H

extern int ctty_fd;

void set_ctty();
void become_daemon();

#endif

