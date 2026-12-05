#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include "utils.h"

int main(int argc, char* argv[]){
    int coordinator_port;
    char* remote_name;
    char* local_file;

    if(argc < 3){
        perror("Argomenti mancanti");
        exit(EXIT_FAILURE);
    }

    coordinator_port = atoi(argv[1]);
    char* proto = argv[2];
    if(strcmp(proto,"list") != 0){
        if(argc < 5){
            perror("Argomenti mancanti");
            exit(EXIT_FAILURE);
        }
        remote_name = argv[3];
        local_file = argv[4];
    }
    else{
        remote_name = NULL;
        local_file = NULL;
    }

    int sc = socket(AF_INET,SOCK_STREAM,0);
    struct sockaddr_in sv_addr;
    memset(&sv_addr, 0, sizeof(sv_addr));

    sv_addr.sin_family = AF_INET;
    sv_addr.sin_port = htons(coordinator_port);
    inet_pton(AF_INET,"127.0.0.1",sv_addr.sin_addr);

    if(connect(sc, (struct sockaddr*)&sv_addr, sizeof(sv_addr)) == -1){
        perror("Errore nella connect");
        exit(EXIT_FAILURE);
    }

    if(strcmp(proto,"put") == 0){
        struct stat info;
        if(stat(remote_name,&info) == -1){
            perror("File non esistente");
            exit(EXIT_FAILURE);
        }
        int size_file = info.st_size;
        if(size_file < 0 || size_file > MAX_FILE_SIZE){
            perror("Dimensione errata del file");
            exit(EXIT_FAILURE);
        }

        char file_s[1024];
        sprintf(file_s,"%d",size_file);
        char buf[BUFFER_SIZE] = "";
        strcat(buf,"PUT ");
        strcat(buf,remote_name);
        strcat(buf," ");
        strcat(buf,file_s);
        strcat(buf,"\0");
        printf("stringa da mandare al coord: %s",buf);
        
        send_all(sc,buf,sizeof(buf));

    }else if(strcmp(proto,"get") == 0){

    }else if(strcmp(proto,"list") == 0){

    }else{
        perror("Protocollo non identificato");
        exit(EXIT_FAILURE);
    }

    exit(0);
}