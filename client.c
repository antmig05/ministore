#include "utils.h"

void parse_remote(const char* remote){
     if(strlen(remote)>64 || strlen(remote) == 0){
        perror("Remote name non valido");
        exit(EXIT_FAILURE);
    }

    if(reg_control("[A-Za-z0-9._-]+", remote) != 0  || reg_control("\\.part$", remote) == 0){
        perror("Controllo sulla regex fallito");
        exit(EXIT_FAILURE);
    }
}




int main(int argc, char* argv[]){
    int coordinator_port;
    char* remote_name;
    char* local_file;

    if(argc < 3){
        perror("Argomenti mancanti");
        exit(EXIT_FAILURE);
    }

    coordinator_port = atoi(argv[1]);
    if(check_port(coordinator_port) == -1){
        perror("porta non valida");
        exit(EXIT_FAILURE);
    }
    printf("Coordinator port: %d\n",coordinator_port);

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
    if(inet_pton(AF_INET,LOCALHOST,&sv_addr.sin_addr) == -1){
        perror("Errore nella inet");
        exit(EXIT_FAILURE);
    }

    if(connect(sc, (struct sockaddr*)&sv_addr, sizeof(sv_addr)) == -1){
        perror("Errore nella connect");
        exit(EXIT_FAILURE);
    }

    if(strcmp(proto,"put") == 0){
        printf("Azione: %s\n",proto);
        struct stat info;
        if(stat(local_file,&info) == -1){
            perror("File non esistente");
            exit(EXIT_FAILURE);
        }
        int size_file = info.st_size;

        if(size_file < 0 || size_file > MAX_FILE_SIZE){
            perror("Dimensione errata del file");
            exit(EXIT_FAILURE);
        }

        printf("Local file: %s, size: %d \n",local_file,size_file);
        
        parse_remote(remote_name);

        printf("Remote name: %s\n",remote_name);

        char buf[MAX_CONTROL_LINE];

        snprintf(buf, MAX_CONTROL_LINE, "PUT %s ciao %d\n",remote_name, size_file);
        send_all(sc, buf, strlen(buf));
        

        char  mess_control[BUFFER_SIZE];
        int rec = recv(sc, mess_control, MAX_CONTROL_LINE, 0);
        mess_control[rec] = '\0';
        printf("Ricevuto dal coord: %s",mess_control);


    }else if(strcmp(proto,"get") == 0){

    }else if(strcmp(proto,"list") == 0){

    }else{
        perror("Protocollo non identificato");
        exit(EXIT_FAILURE);
    }

    exit(0);
}