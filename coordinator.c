#include "utils.h"

//STRUCT PER CONNESSIONI ATTIVE
typedef struct {
    int fd;
    int type;
    int storage_id;
    char buf[MAX_CONTROL + 1];
    size_t len;
}Connessione;
//STRUCT PER STORAGE ATTIVI
typedef struct {
    int active;
    int id;
    int port;
    int fd;
}Storage;
//STRUCT PER I FILE ATTIVI
typedef struct{
    int active;
    char name[65];
    size_t size;
    int storage_id;
}File;


int add_conn(Connessione* conns, int sd){
    for(int i=0;i<MAX_CONN;i++){
        if(conns[i].fd == -1){
            conns[i].fd = sd;
            conns[i].type = CONN_UNKNOWN;
            conns[i].len = 0;
            return 0;
        }
    }
    return -1;
}

int main(int argc, char* argv[]){

    Connessione conn[MAX_CONN];
    Storage storages[MAX_STORAGE];
    File files[MAX_FILE]; 

    //init delle strutture
    for(int i=0;i<MAX_CONN;i++){
        conn[i].fd = -1;
    }
    for(int i=0;i<MAX_STORAGE;i++){
        storages->active = 0;
    }
    for(int i=0;i<MAX_FILE;i++){
        files->active = 0;
    }

    int coordinator_port;
    if(argc != 2){
        fprintf(stderr,"Argomenti mancanti");
        exit(EXIT_FAILURE);
    }

    coordinator_port = atoi(argv[1]);

    if(coordinator_port <= 0 || coordinator_port > MAX_PORT){
        fprintf(stderr,"Numero di porta non valida\n");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in sv_addr,cl_addr;
    memset(&sv_addr,0,sizeof(sv_addr));
    int sd = socket(AF_INET,SOCK_STREAM,0);
    if (sd == -1) {
        perror("Errore nella socket");
        exit(EXIT_FAILURE);
    }
    sv_addr.sin_family = AF_INET;
    sv_addr.sin_port = htons(coordinator_port);
    if(inet_pton(AF_INET,LOCALHOST,&sv_addr.sin_addr) <= 0){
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

    fd_set master_set, read_fds;
    FD_ZERO(&master_set);
    FD_SET(sd,&master_set);

    int max_sd = sd;

    while (1){

        read_fds = master_set;

        if(select(max_sd+1, &read_fds, NULL, NULL, NULL) < 0){
            perror("Select");
            break;
        }

        if(FD_ISSET(sd,&read_fds)){
            socklen_t length = strlen(&cl_addr);
            int new_sd = accept(sd, (struct sockaddr*)&cl_addr,&length);
            if(new_sd >= 0){
                if(add_conn(conn, new_sd) == 0){
                    FD_SET(new_sd, &master_set);
                    if(new_sd > max_sd) max_sd = new_sd;
                }else{
                    close(new_sd);
                }
            }
        }

       

    }

    close(sd);
    exit(0);
}