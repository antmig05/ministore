#include "utils.h"

//return: socket
int storage_connection(int storage_port){
    int sd = socket(AF_INET, SOCK_STREAM,0);
    if(sd < 0){
        perror("errore nella crezione della socket");
        exit(-1);
    }

    struct sockaddr_in stor_addr;
    stor_addr.sin_family = AF_INET;
    stor_addr.sin_port = htons(storage_port);
    if(inet_pton(AF_INET, LOCALHOST,&stor_addr.sin_addr) <= 0){
        perror("errore nella inet");
        exit(-1);
    }

    socklen_t len;
    if(connect(sd, (struct sockaddr*)&stor_addr, &len) != 0){
        perror("errore nella connect");
        exit(-1);
    }

    return sd;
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
        

        char mess_control[BUFFER_SIZE];
        int rec = recv(sc, mess_control, MAX_CONTROL_LINE, 0);
        mess_control[rec] = '\0';
        printf("Ricevuto dal coord: %s",mess_control);

        //ora connessione con lo storage dato dal coordinator
        char* tokens[5];
        if(split_command_line(mess_control, tokens, 4) < 0){
            fprintf(stderr, "errore nello split del messaggio");
            exit(-1);
        }

        int storage_port = atoi(tokens[3]);

        int sock_stor = storage_connection(storage_port);

        char mess[MAX_CONTROL_LINE];
        sprintf(mess, "UPLOAD %s %d\n",remote_name, size_file);
        if(send_all(sock_stor, mess, strlen(mess)) != strlen(mess)){
            perror("errore nella send");
            exit(-1);
        }

        char resp[MAX_CONTROL_LINE];
        if(recv_control_message(sock_stor, resp) < 0){
            perror("errore nella ricezione");
            exit(-1);
        }

        printf("Ricevuto dallo storage: %s\n", resp);

        if(strcmp(resp,"READY") != 0){
            exit(-1);
        }

        FILE* file = fopen(local_file, "rb");
        int sent = 0;
        char buf_send[BUFFER_SIZE];

        while(sent < size_file){
            int quantita = BUFFER_SIZE;
            if(quantita > size_file - sent){
                quantita = size_file - sent;
            }

            if(fread(buf_send, 1, quantita, file) != 0){
                fclose(file);
                fprintf(stderr,"errore nella lettura da file\n");
                exit(-1);
            }

            int s = send(sock_stor, buf_send, quantita, 0);
            if(s < 0 || s != quantita){
                perror("errore nella send");
                fclose(file);
                exit(-1);
            }

            sent+= quantita;
        }

        if(fclose(file) != 0){
            exit(-1);
        }

        if(recv_control_message(sock_stor, resp) < 0){
            perror("errore nella ricezione");
            exit(-1);
        }

        printf("Ricevuto dallo storage: %s\n", resp);

        char* to[3];
        if(split_command_line(resp,to,3) < 0){
            fprintf(stderr,"errore nello split");
            exit(-1);
        }

        if(strcmp(to[0], "STORED") != 0){
            exit(-1);
        }


    }else if(strcmp(proto,"get") == 0){

    }else if(strcmp(proto,"list") == 0){

    }else{
        perror("Protocollo non identificato");
        exit(EXIT_FAILURE);
    }

    exit(0);
}