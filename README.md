# UART Communication using termios API

## Overview

This is a simple command-line program written in C for communicating with UART / serial devices on Linux systems using the termios API.

The program allows a user to:

- Open a serial device such as `/dev/ttyS0` or `/dev/ttyUSB0`
- Configure baud rate settings
- Send text input over UART
- Receive responses using either `select()` or `poll()`
- Interactively test UART communication from the terminal

---

## Build

Compile using the Makefile:

```bash
make
```

## Usage

Run the program from the project root directory:

```bash
./uart_terminal [device_path] [baud_rate] [timeout_ms] [select/poll]
```