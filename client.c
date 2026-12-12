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

    if(connect(sd, (struct sockaddr*)&stor_addr, sizeof(stor_addr)) != 0){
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
        exit(-1);
    }

    coordinator_port = atoi(argv[1]);
    if(check_port(coordinator_port) == -1){
        perror("porta non valida");
        exit(-1);
    }
    printf("Coordinator port: %d\n",coordinator_port);

    char* proto = argv[2];
    if(strcmp(proto,"list") != 0){
        if(argc < 5){
            perror("Argomenti mancanti");
            exit(-1);
        }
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
        exit(-1);
    }

    if(connect(sc, (struct sockaddr*)&sv_addr, sizeof(sv_addr)) == -1){
        perror("Errore nella connect");
        exit(-1);
    }

    if(strcmp(proto,"put") == 0){
        remote_name = argv[4];
        local_file = argv[3];
        printf("Azione: %s\n",proto);
        struct stat info;
        if(stat(local_file,&info) == -1){
            perror("File non esistente");
            exit(-1);
        }
        int size_file = info.st_size;

        if(size_file < 0 || size_file > MAX_FILE_SIZE){
            perror("Dimensione errata del file");
            exit(-1);
        }

        printf("Local file: %s, size: %d \n",local_file,size_file);
        
        if(parse_remote_name(remote_name) < 0){
            fprintf(stderr,"errore nome remoto non valido");
            exit(-1);
        }

        char buf[MAX_CONTROL_LINE];
        snprintf(buf, MAX_CONTROL_LINE, "PUT %s %d\n",remote_name, size_file);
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

            if(fread(buf_send, 1, quantita, file) != (size_t)quantita){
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
        remote_name = argv[3];
        local_file = argv[4];

        if(parse_remote_name(remote_name) < 0){
            fprintf(stderr,"errore nome remoto non valido");
            exit(-1);
        }

        char getMsg[MAX_CONTROL_LINE];
        sprintf(getMsg, "GET %s\n",remote_name);
        if(send_all(sc, getMsg,strlen(getMsg)) != strlen(getMsg)){
            perror("errore nella send");
            exit(-1);
        }

        char respFound[MAX_CONTROL_LINE];
        if(recv_control_message(sc, respFound) < 0){
            perror("errore nella ricezione della risposta");
            exit(-1);
        }

        char* tokens[5];
        if(split_command_line(respFound, tokens,5) < 0){
            exit(-1);
        }

        if(strcmp(tokens[0],"FOUND") != 0){
            exit(-1);
        }

        int storage_port = atoi(tokens[3]);
        int size = atoi(tokens[4]);

        int sock_stor = storage_connection(storage_port);
        if(sock_stor < 0){
            exit(-1);
        }


        char downMsg[MAX_CONTROL_LINE];
        sprintf(downMsg,"DOWNLOAD %s\n",remote_name);
        if(send_all(sock_stor,downMsg,strlen(downMsg)) != strlen(downMsg)){
            perror("errore nella send");
            exit(-1);
        }

        char respDwn[MAX_CONTROL_LINE];
        if(recv_control_message(sock_stor,respDwn) < 0){
            perror("errore nella recv");
            exit(-1);
        }

        char* tok[2];
        if(split_command_line(respDwn,tok,2) < 0){
            exit(-1);
        }

        if(strcmp(tok[0],"DATA") != 0){
            exit(-1);
        }

        if(atoi(tok[1]) != size){
            exit(-1);
        }


        char fileName[BUFFER_SIZE];
        sprintf(fileName, "%s.part",local_file);

        FILE* file = fopen(fileName, "wb");
        if(file == NULL){
            fprintf(stderr,"errore nella creazione/apertura del file");
            exit(-1);
        }

        char buf[BUFFER_SIZE];
        int got = 0;
        while(got < size){
            int quanti = BUFFER_SIZE;
            if(quanti > size - got){
                quanti = size - got;
            }

            int ret = recv(sock_stor, buf, quanti, 0);
            if(ret <= 0 || ret != quanti) {
                fclose(file);
                remove(fileName);
                exit(-1);
            }

            if(fwrite(buf, 1, quanti, file) != (size_t)quanti){
                fclose(file);
                remove(fileName);
                exit(-1);
            }

            got+= quanti;
        }

        fclose(file);

        char newName[BUFFER_SIZE];
        sprintf(newName, "%s",local_file);
        rename(fileName, newName);
        
        printf("FILE CREATO\n");

    }else if(strcmp(proto,"list") == 0){

        char listMsg[MAX_CONTROL_LINE];
        sprintf(listMsg,"LIST\n");
        if(send_all(sc, listMsg, strlen(listMsg)) != strlen(listMsg)){
            perror("errore nella send");
            exit(-1);
        }

        char respList[MAX_CONTROL_LINE];
        if(recv_control_message(sc, respList) < 0){
            perror("errore nella recv");
            exit(-1);
        }
        printf("%s\n", respList);

        char* tokens[2];
        if(split_command_line(respList,tokens,2) < 0){
            exit(-1);
        }

        if(strcmp(tokens[0],"FILES") != 0){
            exit(-1);
        }

        int n_file = atoi(tokens[1]);

        while(n_file-- > 0){
            char msg[MAX_CONTROL_LINE];
            if(recv_control_message(sc, msg) < 0){
                perror("errore nella recv");
                exit(-1);
            }
            printf("%s\n",msg);
        }

        char endmsg[MAX_CONTROL_LINE];
        if(recv_control_message(sc, endmsg) < 0){
            perror("errore nella recv");
            exit(-1);
        }
        printf("%s\n",endmsg);
        char* toks[1];
        if(split_command_line(endmsg,toks,1) < 0){
            exit(-1);
        }

        if(strcmp(toks[0],"END") != 0){
            exit(-1);
        }

    }else{
        perror("Protocollo non identificato");
        exit(-1);
    }

    exit(0);
}