#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>
#include <poll.h>
#include <string.h>

#include "uart.h"

/*
 * Reads a message using poll().
 * Waits for UART data until timeout expires.
 * Returns 0 on success, 1 on error.
 */
int read_message_poll(int fd, char *buffer, ssize_t buffer_size, int timeout_ms)
{
    int flags = fcntl(fd, F_GETFL, 0);

    if (flags == -1)
    {
        perror("fcntl");
        return 1;
    }

    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1)
    {
        perror("fcntl");
        return 1;
    }

    struct pollfd fds[1];

    fds[0].fd = fd;
    fds[0].events = POLLIN;

    int ret = poll(fds, 1, timeout_ms);

    if (ret == -1)
    {
        perror("poll");
        return 1;
    }

    if (ret == 0)
    {
        printf("Timeout: No data received.\n");
        buffer[0] = '\0';
        return 0;
    }

    if (!(fds[0].revents & POLLIN))
    {
        fprintf(stderr, "No readable data.\n");
        return 1;
    }

    ssize_t bytes_read = read(fd, buffer, buffer_size - 1);

    if (bytes_read < 0)
    {
        perror("read");
        return 1;
    }

    buffer[bytes_read] = '\0';

    return 0;
}

/*
 * Reads a message using select().
 * Waits for UART data until timeout expires.
 * Returns 0 on success, 1 on error.
 */
int read_message_select(int fd, char *buffer, ssize_t buffer_size, int timeout_ms)
{
    fd_set read_fds;
    struct timeval timeout;

    FD_ZERO(&read_fds);
    FD_SET(fd, &read_fds);

    timeout.tv_sec = timeout_ms / 1000;
    timeout.tv_usec = (timeout_ms % 1000) * 1000;

    int activity = select(fd + 1, &read_fds, NULL, NULL, &timeout);

    if (activity < 0)
    {
        perror("select");
        return 1;
    }

    if (activity == 0)
    {
        printf("Timeout: No data received.\n");
        buffer[0] = '\0';
        return 0;
    }

    if (!FD_ISSET(fd, &read_fds))
    {
        fprintf(stderr, "Descriptor not ready.\n");
        return 1;
    }

    ssize_t bytes_read = read(fd, buffer, buffer_size - 1);

    if (bytes_read < 0)
    {
        perror("read");
        return 1;
    }

    buffer[bytes_read] = '\0';

    return 0;
}

/*
 * Sends a string through UART.
 * Waits until transmission completes.
 * Returns 0 on success, 1 on error.
 */
int send_message(int fd, const char *message)
{
    ssize_t bytes_written = write(fd, message, strlen(message));

    if (bytes_written < 0)
    {
        perror("write");
        return 1;
    }

    if (tcdrain(fd) != 0)
    {
        perror("tcdrain");
        return 1;
    }

    return 0;
}

/*
 * Converts numeric baud rate to termios constant.
 * Returns 0 if unsupported.
 */
static speed_t get_baud_constant(int baud)
{
    switch (baud)
    {
        case 9600:   
            return B9600;
        case 19200:  
            return B19200;
        case 38400:  
            return B38400;
        case 57600:  
            return B57600;
        case 115200: 
            return B115200;
        case 230400: 
            return B230400;
        case 460800: 
            return B460800;
        default:     
            return 0;
    }
}

/*
 * Configures UART settings.
 * Uses 8 data bits, no parity, 1 stop bit, raw mode.
 * Returns 0 on success, 1 on error.
 */
int configure(int fd, int baudrate)
{
    struct termios tty;

    if (tcgetattr(fd, &tty) == -1)
    {
        perror("tcgetattr");
        return 1;
    }

    speed_t speed = get_baud_constant(baudrate);

    if (speed == 0)
    {
        fprintf(stderr, "Unsupported baud rate.\n");
        return 1;
    }

    if (cfsetispeed(&tty, speed) != 0)
    {
        perror("cfsetispeed");
        return 1;
    }

    if (cfsetospeed(&tty, speed) != 0)
    {
        perror("cfsetospeed");
        return 1;
    }

    tty.c_cflag &= ~PARENB;
    tty.c_cflag &= ~CSTOPB;
    tty.c_cflag &= ~CSIZE;
    tty.c_cflag |= CS8;
    tty.c_cflag |= CREAD | CLOCAL;

    tty.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);
    tty.c_iflag &= ~(INLCR | ICRNL | IGNCR);
    tty.c_oflag &= ~OPOST;

    tty.c_cc[VMIN] = 0;
    tty.c_cc[VTIME] = 0;

    if (tcsetattr(fd, TCSANOW, &tty) != 0)
    {
        perror("tcsetattr");
        return 1;
    }

    return 0;
}
