#!/bin/bash

gcc main.c database.c -o database2.exe

echo "SET test hello
GET test
DEL test
EXIT" | ./database2.exe