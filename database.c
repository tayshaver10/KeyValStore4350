#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "database.h"

#define MAX_ENTRIES 1000

typedef struct {
  char hash[256];
  char key[256];
  char value[256];
} HashEntry;

typedef struct {
  char key[256];
  char values[MAX_ENTRIES][256];
  int count;
} ListEntry;

HashEntry hashes[MAX_ENTRIES];
int hash_count = 0;

ListEntry lists[MAX_ENTRIES];
int list_count = 0;

Entry entries[MAX_ENTRIES];
int entry_count = 0;
FILE *db;
Entry backup[MAX_ENTRIES];
int backup_count = 0;
int transaction_active = 0;

HashEntry hash_backup[MAX_ENTRIES];
int hash_backup_count = 0;

ListEntry list_backup[MAX_ENTRIES];
int list_backup_count = 0;

void set(char *key, char *value) {
  for (int i = 0; i < entry_count; i++) {
    if (strcmp(entries[i].key, key) == 0) {
      strcpy(entries[i].value, value);
    
      if (!transaction_active) {
        db = fopen("data.db", "a");
 
        if (db != NULL) {
          fprintf(db, "SET %s %s\n", key, value);
          fclose(db);
        }
      }
      
      return;
    }
  }

  if (entry_count < MAX_ENTRIES) {
    strcpy(entries[entry_count].key, key);
    strcpy(entries[entry_count].value, value);
    entries[entry_count].expires_at = 0;
    entry_count++;

    if (!transaction_active) {
      db = fopen("data.db", "a");
    
      if (db != NULL) {
        fprintf(db, "SET %s %s\n", key, value);
        fclose(db);
      }
    }
  } 
}

char *get(char *key) {
  for (int i = 0; i < entry_count; i++) {
    if (strcmp(entries[i].key, key) == 0) {
      if (entries[i].expires_at != 0 && entries[i].expires_at <= time(NULL)) {
        del(key);
        return NULL;
      }

      return entries[i].value;
    }
  }
 
  return NULL;
}

void del(char *key) {
  for (int i = 0; i < entry_count; i++) {
    if (strcmp(entries[i].key, key) == 0) {
      for (int j = i; j < entry_count - 1; j++) {
        entries[j] = entries[j+1];  
      }

      entry_count--;
      break;
    }
  }

  if (!transaction_active) {
    db = fopen("data.db", "a");
  
    if (db != NULL) {
      fprintf(db, "DEL %s\n", key);
      fclose(db);
    }
  }
}

void begin() {
  if (!transaction_active) {
    backup_count = entry_count;

    for (int i = 0; i < entry_count; i++) {
      backup[i] = entries[i];
    }

    hash_backup_count = hash_count;

    for (int i = 0; i < hash_count; i++) {
      hash_backup[i] = hashes[i];
    }

    list_backup_count = list_count;

    for (int i = 0; i < list_count; i++) {
      list_backup[i] = lists[i];
    }

    transaction_active = 1;
  }
}

void commit() {
  if (!transaction_active) {
    return;
  }

  db = fopen("data.db", "a");

  if (db == NULL) {
    return;
  }

  for (int i = 0; i < entry_count; i++) {
    int changed = 1;

    for (int j = 0; j < backup_count; j++) {
      if (strcmp(entries[i].key, backup[j].key) == 0 &&
          strcmp(entries[i].value, backup[j].value) == 0 &&
          entries[i].expires_at == backup[j].expires_at) {
        changed = 0;
        break;
      }
    }

    if (changed) {
      fprintf(db, "SET %s %s\n", entries[i].key, entries[i].value);

      if (entries[i].expires_at != 0) {
        fprintf(db, "EXPIRE %s %ld\n", entries[i].key,
          (long)entries[i].expires_at);
      }
    }
  }

  for (int i = 0; i < backup_count; i++) {
    int found = 0;

    for (int j = 0; j < entry_count; j++) {
      if (strcmp(backup[i].key, entries[j].key) == 0) {
        found = 1;
        break;
      }
    }

    if (!found) {
      fprintf(db, "DEL %s\n", backup[i].key);
    }
  }

  for (int i = 0; i < hash_count; i++) {
    int changed = 1;

    for (int j = 0; j < hash_backup_count; j++) {
      if (strcmp(hashes[i].hash, hash_backup[j].hash) == 0 &&
          strcmp(hashes[i].key, hash_backup[j].key) == 0 &&
          strcmp(hashes[i].value, hash_backup[j].value) == 0) {
        changed = 0;
        break;
      }
    }

    if (changed) {
      fprintf(db, "HSET %s %s %s\n",
        hashes[i].hash, hashes[i].key, hashes[i].value);
    }
  }

  for (int i = 0; i < hash_backup_count; i++) {
    int found = 0;

    for (int j = 0; j < hash_count; j++) {
      if (strcmp(hash_backup[i].hash, hashes[j].hash) == 0 &&
          strcmp(hash_backup[i].key, hashes[j].key) == 0) {
        found = 1;
        break;
      }
    }

    if (!found) {
      fprintf(db, "HDEL %s %s\n",
        hash_backup[i].hash, hash_backup[i].key);
    }
  }

  for (int i = 0; i < list_count; i++) {
    int changed = 1;

    for (int j = 0; j < list_backup_count; j++) {
      if (strcmp(lists[i].key, list_backup[j].key) == 0 &&
          lists[i].count == list_backup[j].count) {
        int same = 1;

        for (int k = 0; k < lists[i].count; k++) {
          if (strcmp(lists[i].values[k],
              list_backup[j].values[k]) != 0) {
            same = 0;
            break;
          }
        }

        if (same) {
          changed = 0;
        }

        break;
      }
    }

    if (changed) {
      fprintf(db, "LDEL %s\n", lists[i].key);

      for (int j = 0; j < lists[i].count; j++) {
        fprintf(db, "RPUSH %s %s\n",
          lists[i].key, lists[i].values[j]);
      }
    }
  }

  for (int i = 0; i < list_backup_count; i++) {
    int found = 0;

    for (int j = 0; j < list_count; j++) {
      if (strcmp(list_backup[i].key, lists[j].key) == 0) {
        found = 1;
        break;
      }
    }

    if (!found) {
      fprintf(db, "LDEL %s\n", list_backup[i].key);
    }
  }

  fclose(db);

  transaction_active = 0;
}

void abort_transaction() {
  if (transaction_active) {
    entry_count = backup_count;

    for (int i = 0; i < backup_count; i++) {
      entries[i] = backup[i];
    }

    hash_count = hash_backup_count;

    for (int i = 0; i < hash_backup_count; i++) {
      hashes[i] = hash_backup[i];
    }

    list_count = list_backup_count;

    for (int i = 0; i < list_backup_count; i++) {
      lists[i] = list_backup[i];
    }


    transaction_active = 0;
  }
}

void hset(char *hash, char *key, char *value) {
  for (int i = 0; i < hash_count; i++) {
    if (strcmp(hashes[i].hash, hash) == 0 &&
        strcmp(hashes[i].key, key) == 0) {
      strcpy(hashes[i].value, value);

      if (!transaction_active) {
        db = fopen("data.db", "a");
        if (db != NULL) {
          fprintf(db, "HSET %s %s %s\n", hash, key, value);
          fclose(db);
        }
      }
      return;
    }
  }

  if (hash_count < MAX_ENTRIES) {
    strcpy(hashes[hash_count].hash, hash);
    strcpy(hashes[hash_count].key, key);
    strcpy(hashes[hash_count].value, value);
    hash_count++;

    if (!transaction_active) {
      db = fopen("data.db", "a");
      if (db != NULL) {
        fprintf(db, "HSET %s %s %s\n", hash, key, value);
        fclose(db);
      }
    }
  }
}

char *hget(char *hash, char *key) {
  for (int i = 0; i < hash_count; i++) {
    if (strcmp(hashes[i].hash, hash) == 0 &&
        strcmp(hashes[i].key, key) == 0) {
      return hashes[i].value;
    }
  }

  return NULL;
}

void hgetall(char *hash) {
  for (int i = 0; i < hash_count; i++) {
    if (strcmp(hashes[i].hash, hash) == 0) {
      printf("%s %s\n", hashes[i].key, hashes[i].value);
    }
  }
}

void lpush(char *key, char *value) {
  int found = 0;

  for (int i = 0; i < list_count; i++) {
    if (strcmp(lists[i].key, key) == 0) {
      for (int j = lists[i].count; j > 0; j--) {
        strcpy(lists[i].values[j], lists[i].values[j - 1]);
      }

      strcpy(lists[i].values[0], value);
      lists[i].count++;
      found = 1;
      break;
    }
  }

  if (!found && list_count < MAX_ENTRIES) {
    strcpy(lists[list_count].key, key);
    strcpy(lists[list_count].values[0], value);
    lists[list_count].count = 1;
    list_count++;
  }

  if (!transaction_active) {
    db = fopen("data.db", "a");

    if (db != NULL) {
      fprintf(db, "LPUSH %s %s\n", key, value);
      fclose(db);
    }
  }
}

void rpush(char *key, char *value) {
  for (int i = 0; i < list_count; i++) {
    if (strcmp(lists[i].key, key) == 0) {
      strcpy(lists[i].values[lists[i].count], value);
      lists[i].count++;

      if (!transaction_active) {
        db = fopen("data.db", "a");

        if (db != NULL) {
          fprintf(db, "RPUSH %s %s\n", key, value);
          fclose(db);
        }
      }

      return;
    }
  }
  
  if (list_count < MAX_ENTRIES) {
    strcpy(lists[list_count].key, key);
    strcpy(lists[list_count].values[0], value);
    lists[list_count].count = 1;
    list_count++;

    if (!transaction_active) {
      db = fopen("data.db", "a");

      if (db != NULL) {
        fprintf(db, "RPUSH %s %s\n", key, value);
        fclose(db);
      }
    }
  }
}

void lrange(char *key, int start, int stop) {
  for (int i = 0; i < list_count; i++) {
    if (strcmp(lists[i].key, key) == 0) {
      if (stop < 0) {
        stop = lists[i].count - 1;
      }

      if (stop >= lists[i].count) {
        stop = lists[i].count - 1;
      }

      for (int j = start; j <= stop; j++) {
        if (j >= 0) {
          printf("%s\n", lists[i].values[j]);
        }
      }

      return;
    }
  }
}

char *lpop(char *key) {
  static char value[256];

  for (int i = 0; i < list_count; i++) {
    if (strcmp(lists[i].key, key) == 0) {
      if (lists[i].count == 0) {
        return NULL;
      }

      strcpy(value, lists[i].values[0]);

      for (int j = 0; j < lists[i].count - 1; j++) {
        strcpy(lists[i].values[j], lists[i].values[j + 1]);
      }

      lists[i].count--;

      if (!transaction_active) {
        db = fopen("data.db", "a");

        if (db != NULL) {
          fprintf(db, "LDEL %s\n", key);

          for (int j = 0; j < lists[i].count; j++) {
            fprintf(db, "RPUSH %s %s\n", key, lists[i].values[j]);
          }

          fclose(db);
        }
      }

      return value;
    }
  }

  return NULL;
}

void incr(char *key) {
  char *value = get(key);

  if (value == NULL) {
    set(key, "1");
    return;
  }

  int number = atoi(value);
  number++;
  sprintf(value, "%d", number);
  set(key, value);
}

void decr(char *key) {
  char *value = get(key);

  if (value == NULL) {
    set(key, "-1");
    return;  
  }
  
  int number = atoi(value);
  number--;
  sprintf(value, "%d", number);
  set(key, value);
}

void flushdb() {
  entry_count = 0;
  hash_count = 0;
  list_count = 0;

  if (!transaction_active) {
    db = fopen("data.db", "a");

    if (db != NULL) {
      fprintf(db, "FLUSHDB\n");
      fclose(db);
    }
  }
}

int exists(char *key) {
  for (int i = 0; i < entry_count; i++) {
    if (strcmp(entries[i].key, key) == 0) {
      if (entries[i].expires_at != 0 && entries[i].expires_at <= time(NULL)) {
        del(key);
        return 0;
      }
      
      return 1;
    }
  }

  return 0;
}

void expire(char *key, int seconds) {
  for (int i = 0; i < entry_count; i++) {
    if (strcmp(entries[i].key, key) == 0) {
      entries[i].expires_at = time(NULL) + seconds;
    
      if (!transaction_active) {
        db = fopen("data.db", "a");

        if (db != NULL) {
          fprintf(db, "EXPIRE %s %ld\n", key,
            (long)entries[i].expires_at);
          fclose(db);
        }
      }

      return;
    }
  }
}

int ttl(char *key) {
  for (int i = 0; i < entry_count; i++) {
    if (strcmp(entries[i].key, key) == 0) {
      if (entries[i].expires_at == 0) {
        return -1;
      }
      
      int remaining = entries[i].expires_at - time(NULL);

      if (remaining <= 0) {
        del(key);
        return -2;
      }

      return remaining;
    }
  }

  return -2;
}

void range(char *start, char *end) {
  for (int i = 0; i < entry_count; i++) {
    if (entries[i].expires_at != 0 && entries[i].expires_at <= time(NULL)) {
      del(entries[i].key);
      i--;
      continue;
    }

    if (strcmp(entries[i].key, start) >= 0 &&
        (end[0] == '\0' || strcmp(entries[i].key, end) <= 0)) {
      printf("%s\n", entries[i].key);
    }
  }

  printf("END\n");
}

void mset(char *keys[], char *values[], int count) {
  for (int i = 0; i < count; i++) {
    set(keys[i], values[i]);
  }
}

void mget(char *keys[], int count) {
  for (int i = 0; i < count; i++) {
    char *result = get(keys[i]);

    if (result != NULL) {
      printf("%s\n", result);
    }
    else {
      printf("(nil)\n");
    }
  }
}

void load_database() {
  transaction_active = 1;
  db = fopen("data.db", "a+");

  if (db == NULL) {
    transaction_active = 0;
    return;
  }

  char command[20];
  char key[256];
  char value[256];

  rewind(db);

  while (fscanf(db, "%19s", command) == 1) {
    if (strcmp(command, "SET") == 0) {
      if (fscanf(db, "%255s %255s", key, value) != 2) {
        break;
      }

      int found = 0;

      for (int i = 0; i < entry_count; i++) {
        if (strcmp(entries[i].key, key) == 0) {
          strcpy(entries[i].value, value);
          found = 1;
          break;
        }
      }

      if (!found && entry_count < MAX_ENTRIES) {
        strcpy(entries[entry_count].key, key);
        strcpy(entries[entry_count].value, value);
        entries[entry_count].expires_at = 0;
        entry_count++;
      }
    }
    else if (strcmp(command, "DEL") == 0) {
      if (fscanf(db, "%255s", key) != 1) {
        break;
      }

      for (int i = 0; i < entry_count; i++) {
        if (strcmp(entries[i].key, key) == 0) {
          for (int j = i; j < entry_count - 1; j++) {
            entries[j] = entries[j + 1];
          }

          entry_count--;
          break;
        }
      }
    }

    else if (strcmp(command, "EXPIRE") == 0) {
      long expires_at;

      if (fscanf(db, "%255s %ld", key, &expires_at) != 2) {
        break;
      }

      for (int i = 0; i < entry_count; i++) {
        if (strcmp(entries[i].key, key) == 0) {
          entries[i].expires_at = (time_t)expires_at;
          break;
        }
      }
    }

    else if (strcmp(command, "HSET") == 0) {
      char hash[256];
      char key[256];
      char value[256];

      if (fscanf(db, "%255s %255s %255s", hash, key, value) != 3) {
        break;
      }

      int found = 0;

      for (int i = 0; i < hash_count; i++) {
        if (strcmp(hashes[i].hash, hash) == 0 &&
            strcmp(hashes[i].key, key) == 0) {
          strcpy(hashes[i].value, value);
          found = 1;
          break;
        }
      }

      if (!found && hash_count < MAX_ENTRIES) {
        strcpy(hashes[hash_count].hash, hash);
        strcpy(hashes[hash_count].key, key);
        strcpy(hashes[hash_count].value, value);
        hash_count++;
      }
    }
    
    else if (strcmp(command, "HDEL") == 0) {
      char hash[256];
      char key[256];

      if (fscanf(db, "%255s %255s", hash, key) != 2) {
        break;
      }

      for (int i = 0; i < hash_count; i++) {
        if (strcmp(hashes[i].hash, hash) == 0 &&
            strcmp(hashes[i].key, key) == 0) {
          for (int j = i; j < hash_count - 1; j++) {
            hashes[j] = hashes[j + 1];
          }

          hash_count--;
          break;
        }
      }
    }

    else if (strcmp(command, "LPUSH") == 0) {
      char key[256];
      char value[256];

      if (fscanf(db, "%255s %255s", key, value) != 2) {
        break;
      }

      lpush(key, value);
    }

    else if (strcmp(command, "RPUSH") == 0) {
      char key[256];
      char value[256];

      if (fscanf(db, "%255s %255s", key, value) != 2) {
        break;
      }

      rpush(key, value);
    }
  
    else if (strcmp(command, "LDEL") == 0) {
      char key[256];

      if (fscanf(db, "%255s", key) != 1) {
        break;
      }

      for (int i = 0; i < list_count; i++) {
        if (strcmp(lists[i].key, key) == 0) {
          for (int j = i; j < list_count - 1; j++) {
            lists[j] = lists[j + 1];
          }

          list_count--;
          break;
        }
      }
    }

    else if (strcmp(command, "FLUSHDB") == 0) {
      entry_count = 0;
      hash_count = 0;
      list_count = 0;
    }
  }

  transaction_active = 0;
  fclose(db);
}

void close_database() {
}