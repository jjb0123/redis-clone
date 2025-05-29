#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <pthread.h>

void* handle_function(void* arg) {
	int client_fd = *(int *)arg;
	free(arg);

	const char *expected = "*1\r\n$4\r\nPING\r\n";
	size_t expected_len = strlen(expected);
	const char *response = "+PONG\r\n";

	while (1) {
		char buffer[1024] = {0};
		printf(buffer);
		ssize_t n = read(client_fd, buffer, sizeof(buffer) - 1);  
		if (n <= 0) break;

		buffer[n] = '\0';
		printf("Received: %.*s\n", (int)n, buffer);
		char *ptr = buffer;
		while ((ptr = strstr(ptr, expected)) != NULL) {
			write(client_fd, response, strlen(response));
			ptr += expected_len;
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
