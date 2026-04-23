#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>
#include <poll.h>

#define BUFFER_SIZE 256

int read_message_poll(int fd, char * buffer, ssize_t buffer_size, int timeout_ms);
int read_message_select(int fd, char * buffer, ssize_t buffer_size, int timeout_ms);
int send_message(int fd, const char *message);
int configure(int fd, int baudrate);