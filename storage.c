#include "utils.h"
#include <signal.h>



int send_error(int sd, const char* err){
    send_all(sd,err, strlen(err));
    return -1; 
}

int recv_payload(ConnBuf* c,char* dir ,char* remote, int size){

    char name[BUFFER_SIZE], new_name[BUFFER_SIZE];
    sprintf(name,"%s/%s.part",dir,remote);
    sprintf(new_name,"%s/%s",dir, remote);

    FILE* file = fopen(name, "wb");
    if(file == NULL){
        fprintf(stderr,"errore nell'apertura del file\n");
        return send_error(c->fd, "ERR IO\n");
    }

    char buf[BUFFER_SIZE];
    int got = 0;    

    while(got < size){
        int len = BUFFER_SIZE;
        if(len > size-got){
            len = size-got;
        }
        int ret = conn_read_rest(c, buf, len);
        if(ret <= 0){
            fclose(file);
            remove(name);
            return -1;
        }
        
        if (fwrite(buf, 1, (size_t)ret, file) != (size_t)ret) {
            fclose(file);
            remove(name);
            return send_error(c->fd, "ERR IO\n");
        }
        got += ret;
    }

    if(fclose(file) != 0){
        remove(name);
        return send_error(c->fd, "ERR IO\n");
    }

    if(rename(name, new_name) != 0){
        remove(name);
        return send_error(c->fd, "ERR IO\n");
    }

    return got;
}

int handle_upload(ConnBuf* c, char* storage_dir, char* tokens[], int num_arg){
    if(num_arg != 3){
        return send_error(c->fd, "ERR BAD_REQUEST\n");
    }
    char* remote_name = tokens[1];
    int size = parse_integer(tokens[2]);
    if(parse_remote_name(remote_name) < 0){
        return send_error(c->fd, "ERR INVALID_NAME\n");
    }

    if(size < 0 || size > MAX_FILE_SIZE){
        return send_error(c->fd, "ERR INVALID_SIZE\n");
    }

    struct stat info;
    char name[BUFFER_SIZE], name_part[BUFFER_SIZE];
    sprintf(name, "%s/%s", storage_dir, remote_name);
    sprintf(name_part,"%s/%s.part", storage_dir,remote_name);
    if(stat(name, &info) == 0 || stat(name_part,&info) == 0){
        return send_error(c->fd, "ERR FILE_EXISTS\n");
    }

    char mess[MAX_CONTROL_LINE];
    sprintf(mess, "READY\n");
    if(send_all(c->fd, mess, strlen(mess)) != (ssize_t)strlen(mess)){
        perror("errore nella send");
        return -1;
    }

    //ricevo payload dal client
    if(recv_payload(c,storage_dir ,remote_name, size) < 0){
        perror("errore nella ricezione del payload");
        return -1;
    }

    return 0;
}

int handle_download(int sd, char* storage_dir, char* tokens[], int num_arg){

    if(num_arg != 2){
        return send_error(sd, "ERR BAD_REQUEST\n");
    }

    char* remote = tokens[1];

    if(parse_remote_name(remote) < 0){
        return send_error(sd, "ERR INVALID_NAME\n");
    }

    char location[BUFFER_SIZE];
    sprintf(location,"%s/%s", storage_dir, remote);

    struct stat info;
    if(stat(location,&info) == -1){
        return send_error(sd, "ERR NOT_FOUND\n");
    }

    int size = info.st_size;


    FILE *file = fopen(location, "rb");
    if(file == NULL){
        return send_error(sd, "ERR IO\n");
    }

    char mess[MAX_CONTROL_LINE];
    sprintf(mess, "DATA %d\n",size);
    if(send_all(sd, mess, strlen(mess)) != (ssize_t)strlen(mess)){
        perror("errore nella send");
        return -1;
    }

    

    int sent = 0;
    char buf[BUFFER_SIZE];

    while(sent < size){
        int quantita = BUFFER_SIZE;
        if(quantita > size - sent){
            quantita = size - sent;
        }

        if(fread(buf, 1, quantita, file) != (size_t)quantita){
            fclose(file);
            fprintf(stderr,"errore nella lettura da file\n");
            return -1;
        }

        int s = send_all(sd, buf, quantita);
        if(s < 0 || s != quantita){
            perror("errore nella send");
            fclose(file);
            return -1;
        }

        sent+= quantita;

    }

    if(fclose(file) != 0){
        return -1;
    }

    return 0;
}


int main(int argc, char* argv[]){
    signal(SIGPIPE, SIG_IGN);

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

    int opt = 1;
    if (setsockopt(sd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
        perror("setsockopt");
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
    if(send_all(cd, mess, strlen(mess)) != (ssize_t)strlen(mess)){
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
    if(strcmp(tokens[0],"REGISTERED") != 0){
        fprintf(stderr,"ricevuto qualcosa di errato");
        exit(-1);
    }
    
    //parte di gestione dei client sequenziale...

    fd_set master_fd, read_fd;
    FD_ZERO(&master_fd);
    FD_SET(sd, &master_fd);
    FD_SET(cd,&master_fd);
    int max_fd = (sd > cd) ? sd : cd;

    while(1){
        read_fd = master_fd;

        //aggiungo la select per verificare quando il coordinator chiude la connessione, quindi chiudo la socket in ascolto sui client
        if(select(max_fd + 1, &read_fd, NULL, NULL, NULL) < 0){
            perror("errore nella select");
            exit(-1);
        }

        if(FD_ISSET(cd, &read_fd)){
            //il coordinator ha chiuso la connessione
            close(sd);
            close(cd);
            exit(-1);
        }

        if(FD_ISSET(sd, &read_fd)){
            socklen_t length = sizeof(cl_addr);
            int new_sd = accept(sd, (struct sockaddr*)&cl_addr, &length);
            if(new_sd == -1){
                perror("errore nell'accettare un client");
                exit(-1);
            }
            //buffer di connessione con il client
            ConnBuf c;
            connInit(&c, new_sd);
            int ret;

            char command[MAX_CONTROL_LINE];
            ret = conn_read_line(&c,command, MAX_CONTROL_LINE);
            if(ret == -1){
                send_error(new_sd, "ERR BAD_REQUEST\n");
                close(new_sd);
                continue;
            }
            if(ret == -2){
                close(new_sd);
                continue;
            }
            printf("Client mi ha inviato: %s\n", command);
            char* tokens[5];
            int num_arg = 0;
            if((num_arg = split_command_line(command, tokens, 5)) == -1){
                send_error(new_sd, "ERR BAD_REQUEST\n");
                close(new_sd);
                continue;
            }

            if(strcmp(tokens[0], "UPLOAD") == 0){
                if(handle_upload(&c, storage_dir, tokens, num_arg) < 0){
                    close(new_sd);
                    continue;
                }
                //notifica al coordinator STORED
                char* remote = tokens[1];
                int size = parse_integer(tokens[2]);
                char stor[MAX_CONTROL_LINE];
                sprintf(stor, "STORED %s %d\n",remote, size);
                if(send_all(cd, stor, strlen(stor)) != (ssize_t)strlen(stor)){
                    char name[BUFFER_SIZE];
                    sprintf(name,"%s/%s",storage_dir, remote);
                    remove(name);
                    send_error(c.fd, "ERR IO\n");
                    exit(-1);
                }
                
                char resp[MAX_CONTROL_LINE];
                if(recv_control_message(cd, resp) < 0){
                    char name[BUFFER_SIZE];
                    sprintf(name,"%s/%s",storage_dir, remote);
                    remove(name);
                    send_error(c.fd, "ERR IO\n");
                    exit(-1);
                }

                if(strcmp(resp,"ACK") != 0){
                    char name[BUFFER_SIZE];
                    sprintf(name,"%s/%s",storage_dir, remote);
                    remove(name);
                    send_error(c.fd, "ERR IO\n");
                    exit(-1);
                }

                //messaggio di stored al client
                if(send_all(c.fd, stor, strlen(stor)) != (ssize_t)strlen(stor)){
                    close(new_sd);
                    continue;
                }

                close(new_sd);
            }else if(strcmp(tokens[0],"DOWNLOAD") == 0){
                if(handle_download(new_sd, storage_dir, tokens, num_arg) < 0){
                    close(new_sd);
                    continue;
                }
                close(new_sd); 
            }else{
                send_error(new_sd, "ERR BAD_REQUEST\n");
                close(new_sd);
            }
        }
        

    }

    
}