#include "utils.h"

int main(int argc, char* argv[]){

    int storage_id;

    if(argc != 4){
        fprintf(stderr,"Argomenti non validi");
        exit(-1);
    }
    int coordinator_port = atoi(argv[1]);
    if(parse_port_number(coordinator_port) < 0){
        fprintf(stderr,"Port number invalid");
        exit(-1);
    }
    int storage_port = atoi(argv[2]);
    if(parse_port_number(storage_port) < 0){
        fprintf(stderr,"Port number invalid");
        exit(-1);
    }

    char* storage_dir = argv[3];
    struct stat info;
    if(stat(storage_dir, &info) == -1){
        perror("file o directory inesistente");
        exit(-1);
    }
    if(!S_ISDIR(info.st_mode)){
        perror("lo storage_dir non e' una directory");
        exit(-1);
    }

    struct sockaddr_in sv_addr, cl_addr;
    int sd = socket(AF_INET, SOCK_STREAM, 0);
    sv_addr.sin_family = AF_INET;
    sv_addr.sin_port = htons(storage_port);
    if(inet_pton(AF_INET, LOCALHOST,&sv_addr.sin_addr) <= 0){
        perror("errore nella inet");
        exit(-1);
    }

    if(bind(sd,(struct sockaddr*)&sv_addr,sizeof(sv_addr)) == -1){
        perror("errore nella bind");
        exit(-1);
    }

    if(listen(sd, 5) == -1){
        perror("errore nella listen");
        exit(-1);
    }


    struct sockaddr_in cord_add;
    int cd = socket(AF_INET,SOCK_STREAM,0);
    cord_add.sin_family = AF_INET;
    cord_add.sin_port = htons(coordinator_port);
    if(inet_pton(AF_INET, LOCALHOST, &cord_add.sin_addr) <= 0){
        perror("errore nella inet coordinator");
        exit(-1);
    }

    if(connect(cd, (struct sockaddr*)&cord_add, sizeof(cord_add)) == -1){
        perror("errore nella connect");
        exit(-1);
    }

    //parte register con il coordinator...

    char mess[MAX_CONTROL_LINE];
    sprintf(mess, "REGISTER %d\n", storage_port);
    if(send_all(cd, mess, strlen(mess)) != strlen(mess)){
        perror("errore nella send");
        exit(-1);
    }

    char response[MAX_CONTROL_LINE];
    if(recv_control_message(cd, response) < 0){
        perror("errore nella recv");
        exit(-1);
    }

    printf("Coordinator mi ha risposto con: %s\n", response);
    char* tokens[2];
    if(split_command_line(response, tokens, 2) < 0){
        fprintf(stderr,"num di argomenti o argomenti errati");
        exit(-1);
    }
    storage_id = atoi(tokens[1]);

    

    //parte di gestione dei client sequenziale...

    while(1){
        
    }

    
}