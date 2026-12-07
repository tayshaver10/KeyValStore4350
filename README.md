# Simple Key-Value Store

## Description
A command-line key-value store written in C. The program allows users to store, retrieve, update, and delete data using commands.

## Features
- SET and GET
- DEL and EXISTS
- MSET and MGET
- EXPIRE and TTL
- RANGE
- Transactions
- Hashes
- Lists
- Counters
- FLUSHDB
- Persistent storage using `data.db`

## Compilation
Compile the program using:

```bash
gcc main.c database.c -o database2.exe
```

## Running
Run the program:

```bash
./database2.exe
```

## Testing
The project includes a test script in the `tests` directory.

## Author
Taylor Shaver
