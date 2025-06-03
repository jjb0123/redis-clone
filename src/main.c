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
#include "kv_store.h"

void* handle_function(void* arg) {
	int client_fd = *(int *)arg;
	free(arg);

	const char *expected = "*1\r\n$4\r\nPING\r\n";
	size_t expected_len = strlen(expected);
	const char *response = "+PONG\r\n";

	while (1) {
		char buffer[1024] = {0};
		ssize_t n = read(client_fd, buffer, sizeof(buffer) - 1);  
		if (n <= 0) break;

		buffer[n] = '\0';
		printf("Received: %.*s\n", (int)n, buffer);
		char command[16] = {0};
		char payload[512] = {0};
		char key[256] = {0};
		char value[256] = {0};

		//  PING COMMAND
		if (sscanf(buffer, "*1\r\n$%*d\r\n%15s\r\n", command) == 1) {
			for (int i = 0; command[i]; i++) command[i] = toupper(command[i]);
			if (strcmp(command, "PING") == 0) {
				const char *resp = "+PONG\r\n";
				write(client_fd, resp, strlen(resp));
			} else {
				const char *unknown = "-ERR unknown command\r\n";
				write(client_fd, unknown, strlen(unknown));
    		} 
		}
		// ECHO COMMAND
		else if (sscanf(buffer, "*2\r\n$4\r\n%15s\r\n$%*d\r\n%511[^\r]", command, payload) == 2) {
			for (int i = 0; command[i]; i++) command[i] = toupper(command[i]);
			if (strcmp(command, "ECHO") == 0) {
				char reply[600];
				snprintf(reply, sizeof(reply), "$%lu\r\n%s\r\n", strlen(payload), payload);
				write(client_fd, reply, strlen(reply));
			} else {
				const char *unknown = "-ERR unknown command\r\n";
				write(client_fd, unknown, strlen(unknown));
			}

		// GET COMMAND
		} else if (sscanf(buffer, "*2\r\n$3\r\n%15s\r\n$%*d\r\n%511[^\r]", command, key) == 2) {
			for (int i = 0; command[i]; i++) command[i] = toupper(command[i]);
			if (strcmp(command, "GET") == 0) {
				const char* result = get_value(key);
				if (result != NULL) {
					char reply[600];
					snprintf(reply, sizeof(reply), "$%lu\r\n%s\r\n", strlen(result), result);
					write(client_fd, reply, strlen(reply));
				} else {
					const char* nil_reply = "$-1\r\n";
					write(client_fd, nil_reply, strlen(nil_reply));
				}
			} else {
				const char *unknown = "-ERR unknown command\r\n";
				write(client_fd, unknown, strlen(unknown));
			}
		

		// SET COMMAND		
		} else if (sscanf(buffer, "*3\r\n$3\r\n%15s\r\n$%*d\r\n%255[^\r]\r\n$%*d\r\n%255[^\r]", command, key, value) == 3) {
			for (int i = 0; command[i]; i++) command[i] = toupper(command[i]);
			if (strcmp(command, "SET") == 0) {
				set_value(key, value);
				const char* ok_reply = "+OK\r\n";
				write(client_fd, ok_reply, strlen(ok_reply));

			} else {
				const char *unknown = "-ERR unknown command\r\n";
				write(client_fd, unknown, strlen(unknown));
			}
		} else 	{
			const char *invalid = "-ERR invalid request\r\n";
			write(client_fd, invalid, strlen(invalid));
		}
	}
	close(client_fd);
	return NULL;
}

int main() {
	// Disable output buffering
	setbuf(stdout, NULL);
	setbuf(stderr, NULL);
	
	// You can use print statements as follows for debugging, they'll be visible when running tests.
	printf("Logs from your program will appear here!\n");

	// Uncomment this block to pass the first stage
	//
	int server_fd, client_addr_len;
	struct sockaddr_in client_addr;
	
	server_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (server_fd == -1) {
		printf("Socket creation failed: %s...\n", strerror(errno));
		return 1;
	}
	
	// Since the tester restarts your program quite often, setting SO_REUSEADDR
	// ensures that we don't run into 'Address already in use' errors
	int reuse = 1;
	if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
		printf("SO_REUSEADDR failed: %s \n", strerror(errno));
		return 1;
	}
	
	struct sockaddr_in serv_addr = { .sin_family = AF_INET ,
									 .sin_port = htons(6379),
									 .sin_addr = { htonl(INADDR_ANY) },
									};
	
	if (bind(server_fd, (struct sockaddr *) &serv_addr, sizeof(serv_addr)) != 0) {
		printf("Bind failed: %s \n", strerror(errno));
		return 1;
	}
	
	int connection_backlog = 5;
	if (listen(server_fd, connection_backlog) != 0) {
		printf("Listen failed: %s \n", strerror(errno));
		return 1;
	}
	
	printf("Waiting for a client to connect...\n");
	while (1) {
		client_addr_len = sizeof(client_addr);
		int client_fd = accept(server_fd, (struct sockaddr *) &client_addr, &client_addr_len);
		if (client_fd == -1) {
			printf("Accept failed: %s\n", strerror(errno));
			continue;
		}
		printf("Client connected\n");
		int *client_fd_ptr = malloc(sizeof(int));
		*client_fd_ptr = client_fd;

		pthread_t thread_id;
		pthread_create(&thread_id, NULL, handle_function, client_fd_ptr);
		pthread_detach(thread_id);
	}
	close(server_fd);
	return 0;
}
