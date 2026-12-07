#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "database.h"

int main() {
  char line[1024];

  load_database();

  while (1) {
    if (fgets(line, sizeof(line), stdin) == NULL) {
      break;
    }

    char *token = strtok(line, " \t\n");

    if (token != NULL && strcmp(token, "SET") == 0) {
      char *key = strtok(NULL, " \t\n");
      char *value = strtok(NULL, " \t\n");

      if (key != NULL && value != NULL) {
        set(key, value);
      }
    }

    else if (token != NULL && strcmp(token, "GET") == 0) {
      char *key = strtok(NULL, " \t\n");

      if (key != NULL) {
        char *result = get(key);

        if (result != NULL) {
          printf("%s\n", result);
        }
      }  
    }
    else if (token != NULL && strcmp(token, "DEL") == 0) {
      char *key = strtok(NULL, " \t\n");

      if (key != NULL) {
        printf("%d\n", exists(key));
        del(key);
      }
    }
    else if (token != NULL && strcmp(token, "EXISTS") == 0) {
      char *key = strtok(NULL, " \t\n");

      if (key != NULL) {
        printf("%d\n", exists(key));
      }
    }

    else if (token != NULL && strcmp(token, "EXPIRE") == 0) {
      char *key = strtok(NULL, " \t\n");
      char *seconds = strtok(NULL, " \t\n");

      if (key != NULL && seconds != NULL) {
        int result = exists(key);
        expire(key, atoi(seconds));
        printf("%d\n", result);
      }
    }
    
    else if (token != NULL && strcmp(token, "TTL") == 0) {
      char *key = strtok(NULL, " \t\n");

      if (key != NULL) {
        printf("%d\n", ttl(key));
      }
    }

    else if (token != NULL && strcmp(token, "RANGE") == 0) {
      char *start = strtok(NULL, " \t\n");
      char *end = strtok(NULL, " \t\n");

      if (end == NULL || strcmp(end, "\"\"") == 0) {
          end = "";
      }

        range(start, end);
    }
    else if (token != NULL && strcmp(token, "MSET") == 0) {
      char *keys[100];
      char *values[100];
      int count = 0;

      while (count < 100) {
        char *key = strtok(NULL, " \t\n");
        char *value = strtok(NULL, " \t\n");

        if (key == NULL || value == NULL) {
          break;
        }

        keys[count] = key;
        values[count] = value;
        count++;
      }

      mset(keys, values, count);
    }

    
    else if (token != NULL && strcmp(token, "MGET") == 0) {
      char *keys[100];
      int count = 0;

      while (count < 100) {
        char *key = strtok(NULL, " \t\n");

        if (key == NULL) {
          break;
        }

        keys[count] = key;
        count++;
      }

      mget(keys, count);
    }

    else if (token != NULL && strcmp(token, "BEGIN") == 0) {
      begin();
    }

    else if (token != NULL && strcmp(token, "COMMIT") == 0) {
      commit();
    }

    else if (token != NULL && strcmp(token, "ABORT") == 0) {
      abort_transaction();
    }

    else if (token != NULL && strcmp(token, "HSET") == 0) {
      char *hash = strtok(NULL, " \t\n");
      char *key = strtok(NULL, " \t\n");
      char *value = strtok(NULL, " \t\n");

      if (hash != NULL && key != NULL && value != NULL) {
        hset(hash, key, value);
      }
    }

    else if (token != NULL && strcmp(token, "HGET") == 0) {
      char *hash = strtok(NULL, " \t\n");
      char *key = strtok(NULL, " \t\n");

      if (hash != NULL && key != NULL) {
        char *result = hget(hash, key);

        if (result != NULL) {
          printf("%s\n", result);
        }
        else {
          printf("(nil)\n");
        }
      }
    }

    else if (token != NULL && strcmp(token, "HGETALL") == 0) {
      char *hash = strtok(NULL, " \t\n");

      if (hash != NULL) {
        hgetall(hash);
      }
    }

    else if (token != NULL && strcmp(token, "LPUSH") == 0) {
      char *key = strtok(NULL, " \t\n");
      char *value = strtok(NULL, " \t\n");

      if (key != NULL && value != NULL) {
        lpush(key, value);
      }
    }

    else if (token != NULL && strcmp(token, "RPUSH") == 0) {
      char *key = strtok(NULL, " \t\n");
      char *value = strtok(NULL, " \t\n");

      if (key != NULL && value != NULL) {
        rpush(key, value);
      }
    }

    else if (token != NULL && strcmp(token, "LRANGE") == 0) {
      char *key = strtok(NULL, " \t\n");
      char *start = strtok(NULL, " \t\n");
      char *stop = strtok(NULL, " \t\n");

      if (key != NULL && start != NULL && stop != NULL) {
        lrange(key, atoi(start), atoi(stop));
      }
    }

    else if (token != NULL && strcmp(token, "LPOP") == 0) {
      char *key = strtok(NULL, " \t\n");
    
      if (key != NULL) {
        char *result = lpop(key);
    
        if (result != NULL) {
          printf("%s\n", result);
        }
      }
    }

    else if (token != NULL && strcmp(token, "INCR") == 0) {
      char *key = strtok(NULL, " \t\n");

      if (key != NULL) {
        incr(key);
        printf("%s\n", get(key));
      }
    }

    else if (token != NULL && strcmp(token, "DECR") == 0) {
      char *key = strtok(NULL, " \t\n");

      if (key != NULL) {
        decr(key);
        printf("%s\n", get(key));
      }
    }

    else if (token != NULL && strcmp(token, "FLUSHDB") == 0) {
      flushdb();
    }

    else if (token != NULL && strcmp(token, "EXIT") == 0) {
      close_database();
      break;
    }

    fflush(stdout);
  }

  return 0;
}