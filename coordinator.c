#include "utils.h"

int main(int argc, char* argv[]){
    int coordinator_port;
    if(argc < 2){
        perror("Argomenti mancanti");
        exit(EXIT_FAILURE);
    }

    coordinator_port = atoi(argv[1]);

    struct sockaddr_in sv_addr,cl_addr;
    memset(&sv_addr,0,sizeof(sv_addr));
    int sd = socket(AF_INET,SOCK_STREAM,0);
    sv_addr.sin_family = AF_INET;
    sv_addr.sin_port = htons(coordinator_port);
    if(inet_pton(AF_INET,"127.0.0.1",&sv_addr.sin_addr) == -1){
        perror("Errore nella inet");
        exit(EXIT_FAILURE);
    }

    if(bind(sd,(struct sockaddr*)&sv_addr,sizeof(sv_addr)) == -1){
        perror("Errore nella bind");
        exit(EXIT_FAILURE);
    }

    if(listen(sd,5) == -1){
        perror("Errore nella listen");
        exit(EXIT_FAILURE);
    }

    socklen_t length = sizeof(cl_addr);
    int new_sd = accept(sd,(struct sockaddr*)&cl_addr,&length);

    char dim_proto[BUFFER_SIZE],dim_remote[BUFFER_SIZE],dim_file[BUFFER_SIZE];
    char proto[BUFFER_SIZE],remote[BUFFER_SIZE],file[BUFFER_SIZE];
    recv_all(new_sd,dim_proto,1);
    recv_all(new_sd,proto,atoi(dim_proto));

    proto[atoi(dim_proto)] = '\0';

    recv_all(new_sd,dim_remote,1);
    recv_all(new_sd,remote,atoi(dim_remote));
    remote[atoi(dim_remote)] = '\0';

    recv_all(new_sd,dim_file,1);
    recv_all(new_sd,file,atoi(dim_file));
    file[atoi(dim_file)] = '\0';

    printf("Ricevuto dal client: %s %s %s\n",proto,remote,file);

    exit(0);
}