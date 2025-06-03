#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <pthread.h>
#include <ctype.h>
#include <kv_store.h>

#define TABLE_SIZE 1024

struct Entry {
	char* key;
	char* value;
	struct Entry* next;
};

struct Entry* table[TABLE_SIZE];

unsigned long hash_string_djb2(const char *str) {
	unsigned long hash = 5381;
	int c;
	while ((c = *str++)) {
		hash = ((hash << 5) + hash) + c;
	}
	return hash;
}

void set_value(const char* key, const char* value) {
	int index = hash_string_djb2(key) % TABLE_SIZE;
	struct Entry* node = table[index];
	while (node != NULL) {
		if (strcmp(node->key, key) == 0) {
			free(node->value);
			node->value = strdup(value);
			return;
		}
		node = node->next;
	}
	struct Entry* new_entry = malloc(sizeof(struct Entry));
	new_entry->key = strdup(key);
	new_entry->value = strdup(value);
	new_entry->next = table[index];
	table[index] = new_entry;
}

const char* get_value(const char* key) {
	int index = hash_string_djb2(key) % TABLE_SIZE;
	struct Entry* node = table[index];
	while (node != NULL) {
		if (strcmp(node->key, key) == 0) {
            return node->value;
        }
        node = node->next;
	}
	return NULL;
}

