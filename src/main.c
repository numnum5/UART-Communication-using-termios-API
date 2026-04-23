#include <stdbool.h>
#include <stdlib.h>

#include "uart.h"

/*
 * Usage:
 *   ./program [device_path] [baud_rate] [timeout_ms] [select/poll]
 *
 * Example:
 *   ./program /dev/ttyS0 9600 500 select
 *
 * Arguments:
 *   device_path   - Serial device file (e.g. /dev/ttyS0, /dev/ttyUSB0)
 *   baud_rate     - Communication speed (e.g. 9600, 115200)
 *   timeout_ms    - Read timeout in milliseconds
 *   select/poll   - Method used to wait for incoming data
 *
 * Behaviour:
 *   - Opens UART device
 *   - Configures serial settings
 *   - Reads user input from terminal
 *   - Sends input over UART
 *   - Waits for reply using select() or poll()
 *   - Prints received response
 *
 * Exit Codes:
 *   0 = Success
 *   1 = Error
 */

int main(int argc, char **argv)
{
    /* Validate command-line argument count */
    if (argc != 5)
    {
        fprintf(stderr,
            "Usage: %s [device_path] [baud_rate] [timeout_ms] [select/poll]\n",
            argv[0]);

        fprintf(stderr,
            "Example: %s /dev/ttyS0 9600 500 select\n",
            argv[0]);

        return 1;
    }

    /* Parse device path */
    const char *device_path = argv[1];

    /* Parse baud rate */
    int baudrate = atoi(argv[2]);

    if (baudrate <= 0)
    {
        fprintf(stderr, "Invalid baud rate: %s\n", argv[2]);
        return 1;
    }

    /* Parse timeout */
    int timeout_ms = atoi(argv[3]);

    if (timeout_ms < 0)
    {
        fprintf(stderr, "Invalid timeout: %s\n", argv[3]);
        return 1;
    }

    /* Determine read method */
    const char *read_method = argv[4];

    bool use_select = (strcmp(read_method, "select") == 0);
    bool use_poll   = (strcmp(read_method, "poll") == 0);

    if (!use_select && !use_poll)
    {
        fprintf(stderr, "Invalid read method: %s\n", argv[4]);
        return 1;
    }

    /* Open UART device */
    int fd = open(device_path, O_RDWR | O_NOCTTY);

    if (fd < 0)
    {
        perror("open");
        return 1;
    }

    /* Configure serial port settings */
    if (configure(fd, baudrate) != 0)
    {
        perror("configure");
        close(fd);
        return 1;
    }

    char input[BUFFER_SIZE];
    char output[BUFFER_SIZE];

    printf("UART Command Terminal\n");
    printf("Type 'exit' to quit.\n");

    /*
     * Main interactive loop:
     * 1. Read command from stdin
     * 2. Send to UART
     * 3. Wait for response
     * 4. Print response
     */
    while (1)
    {
        printf("> ");
        fflush(stdout);

        if (fgets(input, sizeof(input), stdin) == NULL)
        {
            break;
        }

        /* Remove trailing newline */
        input[strcspn(input, "\n")] = '\0';

        /* Exit command */
        if (strcmp(input, "exit") == 0)
        {
            break;
        }

        /* Ignore empty input */
        if (strlen(input) == 0)
        {
            continue;
        }

        /* Send message */
        if (send_message(fd, input) != 0)
        {
            perror("send_message");
            close(fd);
            return 1;
        }

        /* Receive message using selected wait method */
        int status;

        if (use_select)
        {
            status = read_message_select(
                fd,
                output,
                BUFFER_SIZE,
                timeout_ms);
        }
        else
        {
            status = read_message_poll(
                fd,
                output,
                BUFFER_SIZE,
                timeout_ms);
        }

        if (status != 0)
        {
            fprintf(stderr, "Read timeout or receive error\n");
            continue;
        }

        printf("Echo: %s\n", output);
    }

    /* Close UART device */
    if (close(fd) != 0)
    {
        perror("close");
        return 1;
    }

    return 0;
}