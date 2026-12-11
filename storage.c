#include "utils.h"


int send_error(int sd, const char* err){
    send_all(sd,err, strlen(err));
    return -1; 
}

int recv_payload(int fd,char* dir ,char* remote, int size){

    char location[BUFFER_SIZE];
    sprintf(location,"%s/%s.part",dir,remote);

    struct stat info;
    if(stat(location,&info) != NULL){
        return send_error(fd, "ERR FILE_EXITS\n");
    }

    FILE* file = fopen(location, "a");
    if(file == NULL){
        fprintf(stderr,"errore nell'apertura del file\n");
        return send_error(fd, "ERR IO\n");
    }

    char* buf[BUFFER_SIZE];
    int got = 0;    

    while(got < size){
        int len = BUFFER_SIZE;
        if(len < size-got){
            len = size-got;
        }
        int ret = recv(fd, buf, len,0);
        if(ret < 0) return -1;
        if(ret == 0){
            remove(location);
            return -1;
        }
        got += len;
        buf[ret] = '\0';
        fputs(file, buf);
    }

    if(got == size){
        sprintf(location,"%s/%s",dir, remote);
        rename(file, location);
    }

    return got;
}

int handle_upload(int sd, char* storage_dir, char* tokens[], int num_arg){
    if(num_arg != 3){
        return send_error(sd, "ERR BAD_REQUEST\n");
    }
    char* remote_name = tokens[1];
    int size = atoi(tokens[2]);
    if(parse_remote_name(remote_name) < 0){
        return send_error(sd, "ERR INVALID_NAME\n");
    }

    if(size < 0 || size > MAX_FILE_SIZE){
        return send_error(sd, "ERR INVALID_SIZE\n");
    }

    struct stat info;
    if(stat(remote_name, &info) != -1){
        return send_error(sd, "ERR FILE_EXISTS\n");
    }


    char mess[MAX_CONTROL_LINE];
    sprintf(mess, "READY\n");
    if(send_all(sd, mess, strlen(mess)) != strlen(mess)){
        perror("errore nella send");
        return -1;
    }


    if(recv_payload(sd,storage_dir ,remote_name, size) < 0){
        perror("errore nella ricezione del payload");
        return -1;
    }

    sprintf(mess, "STORED %s %d\n", remote_name, size);
    if(send_all(sd, mess, strlen(mess)) != strlen(mess)){
        perror("errore nella send");
        return -1;
    }
    return 0;
}

int handle_download(int sd, char* storage_dir, char* tokens[], int num_arg){

}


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
        socklen_t length = sizeof(cl_addr);
        int new_sd = accept(sd, (struct sockaddr*)&cl_addr, &length);
        if(new_sd == -1){
            perror("errore nell'accettare un client");
            exit(-1);
        }

        char command[MAX_CONTROL_LINE];
        if(recv_control_message(new_sd, command) < 0){
            perror("errore nella recv");
            exit(-1);
        }
        printf("Client mi ha inviato: %s\n", command);
        char* tokens[5];
        int num_arg = 0;
        if((num_arg = split_command_line(command, tokens, 5)) < 0){
            fprintf(stderr, "errore nel parsing dei comandi");
            exit(-1);
        }

        if(strcmp(tokens[0], "UPLOAD") == 0){
            if(handle_upload(new_sd, storage_dir, tokens, num_arg) < 0){
                close(new_sd);
            }
        }else if(strcmp(tokens[0],"DOWNLOAD") == 0){
            if(handle_download(new_sd, storage_dir, tokens, num_arg) < 0){
                close(new_sd);
            }
        }else{
            send_error(new_sd, "ERR BAD_REQUEST\n");
            close(new_sd);
        }

    }

    
}