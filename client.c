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

int check_args(char* proto,int arg){
    if(strcmp(proto, "put") == 0 || strcmp(proto, "get") == 0){
        if(arg != 5) return -1;
    }else if(strcmp(proto, "list") == 0){
        if(arg != 3) return -1;
    }
    return 0;
}

int main(int argc, char* argv[]){
    int coordinator_port;
    char* remote_name;
    char* local_file;

    if(argc < 3){
        perror("Argomenti mancanti");
        exit(-1);
    }

    coordinator_port = parse_integer(argv[1]);
    if(coordinator_port == -1 || parse_port_number(coordinator_port) < 0){
        perror("porta non valida");
        exit(-1);
    }
    printf("Coordinator port: %d\n",coordinator_port);

    char* proto = argv[2];
    if(check_args(proto, argc) < 0){
        fprintf(stderr, "errore: argomenti mancanti");
        exit(-1);
    }

    int size_file;
    
    if(strcmp(proto,"put") == 0){
        remote_name = argv[4];
        local_file = argv[3];
        if(parse_remote_name(remote_name) < 0){
            fprintf(stderr,"errore nome non valido");
            exit(-1);
        }
        struct stat info;
        if(stat(local_file,&info) == -1){
            fprintf(stderr, "localfile inesistente");
            exit(-1);
        }
        size_file = info.st_size;
        if(size_file < 0 || size_file > MAX_FILE_SIZE){
            fprintf(stderr, "dimensione errata del localfile");
            exit(-1);
        }
    }else if(strcmp(proto, "get")==0){
        remote_name = argv[3];
        local_file = argv[4];

        if(parse_remote_name(remote_name) < 0){
            fprintf(stderr,"errore nome non valido");
            exit(-1);
        }

    }else if(strcmp(proto,"list")!=0){
        fprintf(stderr,"errore: protocollo non riconosciuto");
        exit(-1);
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

    ConnBuf cord_buf;
    connInit(&cord_buf, sc);
    if(strcmp(proto,"put") == 0){
        
        char buf[MAX_CONTROL_LINE];
        snprintf(buf, MAX_CONTROL_LINE, "PUT %s %d\n",remote_name, size_file);
        if(send_all(sc, buf, strlen(buf)) != (ssize_t)strlen(buf)){
            fprintf(stderr,"errore nel send del messaggio");
            close(sc);
            exit(-1);
        }
        
        char mess_control[BUFFER_SIZE];
        int rec = conn_read_line(&cord_buf, mess_control, MAX_CONTROL_LINE);
        if(rec < 0){
            fprintf(stderr,"errore nella ricezione del messaggio");
            close(sc);
            exit(-1);
        }
        printf("Ricevuto dal coord: %s",mess_control);

        close(sc);

        //ora connessione con lo storage dato dal coordinator
        char* tokens[5];
        if(split_command_line(mess_control, tokens, 4) < 0){
            fprintf(stderr, "errore nello split del messaggio");
            exit(-1);
        }
        if(strcmp(tokens[0],"STORE") != 0){
            fprintf(stderr,"errore risposta non valida");
            exit(-1);
        }

        int storage_port = parse_integer(tokens[3]);
        if(parse_port_number(storage_port) < 0){
            fprintf(stderr,"errore invalid port");
            exit(-1);
        }

        
        int sock_stor = storage_connection(storage_port);
        int ret_val;

        ConnBuf stor_buf;
        connInit(&stor_buf, sock_stor);

        char mess[MAX_CONTROL_LINE];
        sprintf(mess, "UPLOAD %s %d\n",remote_name, size_file);
        if(send_all(sock_stor, mess, strlen(mess)) != (ssize_t)strlen(mess)){
            perror("errore nella send");
            close(sock_stor);
            exit(-1);
        }

        char resp[MAX_CONTROL_LINE];
        ret_val = conn_read_line(&stor_buf, resp, MAX_CONTROL_LINE);
        if(ret_val < 0){
            perror("errore nella ricezione del messaggio");
            close(sock_stor);
            exit(-1);
        }

        printf("Ricevuto dallo storage: %s\n", resp);

        if(strcmp(resp,"READY") != 0){
            exit(-1);
        }

        FILE* file = fopen(local_file, "rb");
        if(file == NULL){
            fprintf(stderr, "errore nell'apertura del file");
            close(sock_stor);
            exit(-1);
        }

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

            int s = send_all(sock_stor, buf_send, quantita);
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

        ret_val = conn_read_line(&stor_buf, resp, MAX_CONTROL_LINE);
        if(ret_val < 0){
            fprintf(stderr,"errore nella ricezione del messaggio");
            close(sock_stor);
            exit(-1);
        }

        printf("Ricevuto dallo storage: %s\n", resp);

        char* to[4];
        if(split_command_line(resp,to,4) < 0){
            fprintf(stderr,"errore nello split");
            exit(-1);
        }

        if(strcmp(to[0], "STORED") != 0){
            exit(-1);
        }


    }else if(strcmp(proto,"get") == 0){

        int ret_val;

        char getMsg[MAX_CONTROL_LINE];
        sprintf(getMsg, "GET %s\n",remote_name);
        if(send_all(sc, getMsg,strlen(getMsg)) != (ssize_t)strlen(getMsg)){
            perror("errore nella send");
            exit(-1);
        }

        char respFound[MAX_CONTROL_LINE];
        ret_val = conn_read_line(&cord_buf, respFound, MAX_CONTROL_LINE);
        if(ret_val < 0){
            fprintf(stderr,"errore nella ricezione del messaggio");
            close(sc);
            exit(-1);
        }

        char* tokens[5];
        if(split_command_line(respFound, tokens,5) < 0){
            close(sc);
            exit(-1);
        }

        if(strcmp(tokens[0],"FOUND") != 0){
            close(sc);
            exit(-1);
        }

        close(sc);

        int storage_port = parse_integer(tokens[3]);
        if(storage_port<0 || parse_port_number(storage_connection)<0){
            fprintf(stderr, "errore porta non valida");
            exit(-1);
        }
        int size = parse_integer(tokens[4]);
        if(size < 0){
            fprintf(stderr,"intero non valido");
            exit(-1);
        }

        int sock_stor = storage_connection(storage_port);
        if(sock_stor < 0){
            perror("errore nella creazione della socket");
            exit(-1);
        }

        ConnBuf stor_buf;
        connInit(&stor_buf, sock_stor);

        char downMsg[MAX_CONTROL_LINE];
        sprintf(downMsg,"DOWNLOAD %s\n",remote_name);
        if(send_all(sock_stor,downMsg,strlen(downMsg)) != (ssize_t)strlen(downMsg)){
            perror("errore nella send");
            close(sock_stor);
            exit(-1);
        }

        char respDwn[MAX_CONTROL_LINE];
        ret_val = conn_read_line(&stor_buf, respDwn, MAX_CONTROL_LINE);
        if(ret_val < 0){
            perror("errore nella recv del messaggio");
            close(sock_stor);
            exit(-1);
        }

        char* tok[2];
        if(split_command_line(respDwn,tok,2) < 0){
            fprintf(stderr, "errore nello split del messaggio");
            close(sock_stor);
            exit(-1);
        }

        if(strcmp(tok[0],"DATA") != 0){
            close(sock_stor);
            exit(-1);
        }

        int ret_size = parse_integer(tok[1]);
        if(ret_size < 0){
            fprintf(stderr,"errore intero non valido");
            close(sock_stor);
            exit(-1);
        }
        if(ret_size != size){
            fprintf(stderr,"errore: size ricevuta non valida");
            close(sock_stor);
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

            int ret = conn_read_rest(&stor_buf, buf, quanti);
            if(ret <= 0) {
                fclose(file);
                remove(fileName);
                exit(-1);
            }

            if(fwrite(buf, 1, ret, file) != (size_t)ret){
                fclose(file);
                remove(fileName);
                exit(-1);
            }

            got+= ret;
        }

        fclose(file);

        char newName[BUFFER_SIZE];
        sprintf(newName, "%s",local_file);
        rename(fileName, newName);
        
        printf("FILE CREATO\n");

        close(sock_stor);

    }else if(strcmp(proto,"list") == 0){
        int ret_val;

        char listMsg[MAX_CONTROL_LINE];
        sprintf(listMsg,"LIST\n");
        if(send_all(sc, listMsg, strlen(listMsg)) != (ssize_t)strlen(listMsg)){
            perror("errore nella send");
            exit(-1);
        }

        char respList[MAX_CONTROL_LINE];
        ret_val = conn_read_line(&cord_buf, respList, MAX_CONTROL_LINE);
        if(ret_val < 0){
            perror("errore nella read del comando");
            close(sc);
            exit(-1);
        }
        printf("%s\n", respList);

        char* tokens[2];
        if(split_command_line(respList,tokens,2) < 0){
            close(sc);
            exit(-1);
        }

        if(strcmp(tokens[0],"FILES") != 0){
            close(sc);
            exit(-1);
        }

        int n_file = parse_integer(tokens[1]);
        if(n_file < 0){
            close(sc);
            exit(-1);
        }

        while(n_file-- > 0){
            char msg[MAX_CONTROL_LINE];
            ret_val = conn_read_line(&cord_buf, msg, MAX_CONTROL_LINE);
            if(ret_val < 0){
                close(sc);
                exit(-1);
            }
            printf("%s\n",msg);
        }

        char endmsg[MAX_CONTROL_LINE];
        ret_val = conn_read_line(&cord_buf, endmsg, MAX_CONTROL_LINE);
        if(ret_val < 0){
            close(sc);
            exit(-1);
        }
        
        printf("%s\n",endmsg);
        char* toks[1];
        if(split_command_line(endmsg,toks,1) < 0){
            close(sc);
            exit(-1);
        }

        if(strcmp(toks[0],"END") != 0){
            close(sc);
            exit(-1);
        }

        close(sc);

    }

    exit(0);
}