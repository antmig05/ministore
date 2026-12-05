#define BUFFER_SIZE 4096
#define MAX_FILE_SIZE 10485760

ssize_t send_all(int sd, const void* buf, size_t len);

ssize_t recv_all(int sd, void* buf, size_t len);
