#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include "utils.h"



int main(int argc, char* argv[]){
    int coordinator_port,storage_port;
    char* storage_dir;
    if(argc < 4){
        perror("ERR BAD_REQUEST");
        exit(EXIT_FAILURE);
    }
    coordinator_port = atoi(argv[1]);
    storage_port = atoi(argv[2]);
    storage_dir = argv[3];
    
    struct stat info;
    if(stat(storage_dir,&info) == -1){
        perror("ERR NO_STORAGE");
        exit(EXIT_FAILURE);
    }

    int stoage_size = info.st_size;

    

}