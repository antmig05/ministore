#include <stddef.h>
#include <sys/types.h>
#include <regex.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define BUFFER_SIZE 4096
#define MAX_FILE_SIZE 10485760
#define MAX_PORT 65535
#define LOCALHOST "127.0.0.1"
#define MAX_CONTROL_LINE 512

#define MAX_STORAGE 16
#define MAX_FILES 1024
#define MAX_CONN 64

#define CONN_STORAGE 1
#define CONN_CLIENT 2
#define CONN_UNKNOWN 0




ssize_t send_all(int sd, const void* buf, size_t len);

ssize_t recv_all(int sd, void* buf, size_t len);

ssize_t send_control(int sd, const void* buf, size_t len);

ssize_t send_payload(int sd, const void* buf, size_t len);

ssize_t recv_control(int sd, void* buf);

ssize_t recv_payload(int sd, void* buf, size_t);

int reg_control(const char* reg,const char* str);

int check_port(int port);

int parse_remote_name(const char* remote);

int split_command_line(char* command, char* tokens[], int max);