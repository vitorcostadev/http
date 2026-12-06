#!/bin/sh
set -eu

gcc -Wall -Wextra -Iinclude main.c src/*.c -o http_server
