#include "utils.h"

int main(int argc, char* argv[]){
    if(argc != 4){
        fprintf(stderr,"Argomenti non validi");
        exit(EXIT_FAILURE);
    }
    int coordinator_port = atoi(argv[1]);
    if(parse_port_number(coordinator_port) < 0){
        fprintf(stderr,"Port number invalid");
        exit(EXIT_FAILURE);
    }
    int storage_port = atoi(argv[2]);
    if(parse_port_number(storage_port) < 0){
        fprintf(stderr,"Port number invalid");
        exit(EXIT_FAILURE);
    }

    char* storage_dir = argv[3];
    struct stat info;
    if(stat(storage_dir, &info) == -1){
        perror("file o directory inesistente");
        exit(EXIT_FAILURE);
    }
    if(!S_ISDIR(info.st_mode)){
        perror("lo storage_dir non e' una directory");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in sv_addr, cl_addr;
    int sd = socket(AF_INET, SOCK_STREAM, 0);
    sv_addr.sin_family = AF_INET;
    sv_addr.sin_port = htons(storage_port);
    if(inet_pton(AF_INET, LOCALHOST,&sv_addr.sin_addr) <= 0){
        perror("errore nella inet");
        exit(EXIT_FAILURE);
    }

    socklen_t len = sizeof(sv_addr);
    if(bind(sd,(struct sockaddr*)&sv_addr,&len) == -1){
        perror("errore nella bind");
        exit(EXIT_FAILURE);
    }

    if(listen(sd, 5) == -1){
        perror("errore nella listen");
        exit(EXIT_FAILURE);
    }


    struct sockaddr_in cord_add;
    int cd = socket(AF_INET,SOCK_STREAM,0);
    cord_add.sin_family = AF_INET;
    cord_add.sin_port = htons(coordinator_port);
    if(inet_pton(AF_INET, LOCALHOST, &cord_add.sin_addr) <= 0){
        perror("errore nella inet coordinator");
        exit(EXIT_FAILURE);
    }

    if(connect(cd, (struct sockaddr*)&cord_add, sizeof(cord_add)) == -1){
        perror("errore nella connect");
        exit(EXIT_FAILURE);
    }

    //parte register con il coordinator...


    //parte di gestione dei client sequenziale...


    
}