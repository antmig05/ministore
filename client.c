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
    if(inet_pton(AF_INET,"127.0.0.1",&sv_addr.sin_addr) == -1){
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

        printf("Local file: %s, size: %d\n",local_file,size_file);
        
        if(strlen(remote_name)>64 || strlen(remote_name) == 0){
            perror("Remote name non valido");
            exit(EXIT_FAILURE);
        }

        if(reg_control("[A-Za-z0-9._-]+", remote_name) != 0  || reg_control("\\.part$", remote_name) == 0){
            perror("Controllo sulla regex fallito");
            exit(EXIT_FAILURE);
        }

        printf("Remote name: %s\n",remote_name);

        char file_s[1024];
        sprintf(file_s,"%d",size_file);
        
        send_all(sc,"3",1);
        send_all(sc,"PUT",strlen("PUT\0"));
        
        char size_remote_name[1024];
        sprintf(size_remote_name,"%ld",strlen(remote_name));
        send_all(sc,size_remote_name,strlen(size_remote_name));
        send_all(sc,remote_name,strlen(remote_name));
        
        char size_file_s[1024];
        sprintf(size_file_s,"%ld",strlen(file_s));
        send_all(sc,size_file_s,strlen(size_file_s));
        send_all(sc,file_s,strlen(file_s));

    }else if(strcmp(proto,"get") == 0){

    }else if(strcmp(proto,"list") == 0){

    }else{
        perror("Protocollo non identificato");
        exit(EXIT_FAILURE);
    }

    exit(0);
}