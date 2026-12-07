#ifndef DATABASE_H
#define DATABASE_H
#include <time.h>

typedef struct {
    char key[256];
    char value[256];
    time_t expires_at;
} Entry;

void set(char *key, char *value);
char *get(char *key);
void del(char *key);
int exists(char *key);
void expire(char *key, int seconds);
int ttl(char *key);
void range(char *start, char *end);
void begin();
void commit();
void abort_transaction();
void hset(char *hash, char *key, char *value);
char *hget(char *hash, char *key);
void hgetall(char *hash);
void lpush(char *key, char *value);
void rpush(char *key, char *value);
void lrange(char *key, int start, int stop);
char *lpop(char *key);
void incr(char *key);
void decr(char *key);
void flushdb();
void mset(char *keys[], char *values[], int count);
void mget(char *keys[], int count);
void load_database();
void close_database();

#endif