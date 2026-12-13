#include "utils.h"
#include <signal.h>

//STRUCT PER CONNESSIONI ATTIVE
typedef struct {
    int fd;
    int type;
    int storage_id;
    char buf[MAX_CONTROL_LINE + 1];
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
    int size;
    int storage_id;
}File;

//STRUTTURE VISIBILI IN coordinator.c MA INVISIBILI AGLI ALTRI FILE .c
static Connessione conn[MAX_CONN];
static Storage storages[MAX_STORAGE];
static File files[MAX_FILES];
static int next_storage_id = 1;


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

int send_error(int sd, const char* err){
    send_all(sd,err, strlen(err));
    return -1; //SEGNALO CHE È POSSIBILE CHIUDERE LA CONNESSIONE
}

int set_connection(Connessione* c, char* comm){
    if(c->type != CONN_UNKNOWN) return 0;

    if(strcmp(comm, "PUT") == 0 || strcmp(comm,"GET")== 0 || strcmp(comm,"LIST")== 0){
        c->type = CONN_CLIENT;
        return 0;
    }else if(strcmp(comm, "REGISTER") == 0 || strcmp(comm,"STORED") == 0){
        c->type = CONN_STORAGE;
        return 0;
    }
    return -1;
}

int handle_put(Connessione* c, char* args[], int num_args){
    if(num_args != 3){
        return send_error(c->fd, "ERR BAD_REQUEST\n");
    }

    char* remote_name = args[1];

    if(parse_remote_name(remote_name) == -1){
        return send_error(c->fd, "ERR INVALID_NAME\n");
    }

    int size = parse_integer(args[2]);

    if(size < 0 || size > MAX_FILE_SIZE){
        return send_error(c->fd, "ERR INVALID_SIZE\n");
    }

    for(int i=0;i<MAX_FILES;i++){
        if(files[i].active && strcmp(files[i].name,remote_name) == 0){
            return send_error(c->fd, "ERR FILE_EXISTS\n");
        }
    }

    int storage_attivo = -1;
    int min_id = -1;
    for(int i=0;i<MAX_STORAGE;i++){
        if(storages[i].active){
            if(min_id == -1) min_id = storages[i].id;
            if(min_id > storages[i].id) {
                min_id = storages[i].id;
                storage_attivo = i;
            }
        }
    }
    if(storage_attivo == -1){
        return send_error(c->fd,"ERR NO_STORAGE\n");
    }

    char buf[MAX_CONTROL_LINE];
    sprintf(buf, "STORE %d 127.0.0.1 %d\n", storages[storage_attivo].id, storages[storage_attivo].port);
    size_t len = strlen(buf);
    if(send_all(c->fd, buf, len) != (ssize_t)len){
        perror("errore nella send");
        return -1;
    }
    return 0;
}
int handle_get(Connessione* c, char* args[], int num_args){
    if(num_args != 2){
        return send_error(c->fd, "ERR BAD_REQUEST\n");
    }

    char* remote_name = args[1];

    if(parse_remote_name(remote_name) < 0){
        return send_error(c->fd, "ERR INVALID_NAME\n");
    }

    int storage_id = -1,size = -1;
    for(int i=0;i<MAX_FILES;i++){
        if(files[i].active != 0 && strcmp(remote_name, files[i].name) == 0){
            storage_id = files[i].storage_id;
            size = files[i].size;
            break;
        }
    }
    int porta = -1, active = -1;
    for(int i=0;i<MAX_STORAGE;i++){
        if(storages[i].active != 0 && storage_id == storages[i].id){
            porta = storages[i].port;
            active = 1;
            break;
        }
    }
    if(size == -1){
        return send_error(c->fd, "ERR NOT_FOUND\n");
    }
    if(active == -1){
        return send_error(c->fd, "ERR NOT_FOUND\n");
    }

    char mess[MAX_CONTROL_LINE];
    sprintf(mess, "FOUND %d 127.0.0.1 %d %d\n", storage_id, porta, size);

    if(send_all(c->fd, mess, strlen(mess)) != (ssize_t)strlen(mess)){
        perror("errore nella send");
        return -1;
    }

    return 0;
}


struct elem{
    File* f;
    struct elem* pun;
};
void ordered_insert(struct elem** head, File* n){
    
    struct elem* new = malloc(sizeof(struct elem));
    new->f = n;

    struct elem* p = NULL;
    struct elem* q = *head;
    for(; q != NULL && strcmp(q->f->name,n->name) < 0;q = q->pun){
        p = q;
    }
    if(p == NULL){
        new->pun = *head;
        *head= new;
        return;
    }
    p->pun = new;
    new->pun = q;
}
void free_list(struct elem** list){
    if(*list == NULL){
        return;
    }
    struct elem* q = *list;
    for(;q != NULL;){
        struct elem* d = q;
        q = q->pun;
        free(d);
    }
    *list = NULL;
}
int handle_list(Connessione* c, int num_args){

    if(num_args != 1){
        return send_error(c->fd, "ERR BAD_REQUEST\n");
    }

    struct elem* list = NULL;
    
    int num_f = 0;
    for(int i=0;i<MAX_FILES;i++){
        if(files[i].active != 0){
            num_f++;
            ordered_insert(&list, &files[i]);
        }
    }

    char n_file[MAX_CONTROL_LINE];
    sprintf(n_file, "FILES %d\n", num_f);
    if(send_all(c->fd, n_file,strlen(n_file)) != (ssize_t)strlen(n_file)){
        perror("errore nella send");
        return -1;
    }

    for(struct elem* q = list; q != NULL; q = q->pun){
        char el[MAX_CONTROL_LINE];
        sprintf(el, "FILE %s %d %d\n", q->f->name,q->f->size,q->f->storage_id);
        if(send_all(c->fd, el, strlen(el)) != (ssize_t)strlen(el)){
            perror("errore nella send");
            return -1;
        }
    }
    //libero lo heap
    free_list(&list);

    char end[MAX_CONTROL_LINE];
    sprintf(end,"END\n");
    if(send_all(c->fd, end, strlen(end)) != (ssize_t)strlen(end)){
        perror("errore nella send");
        return -1;
    }
    
    return 0;
}
int handle_register(Connessione* c, char* args[], int num_args){

    if(num_args != 2){
        return send_error(c->fd, "ERR BAD_REQUEST\n");
    }

    int port = parse_integer(args[1]);
    if(port < 0){
        return send_error(c->fd, "ERR INVALID_PORT\n");
    }
    if(parse_port_number(port) < 0){
        return send_error(c->fd, "ERR INVALID_PORT\n");
    }

    int storage = -1;
    for(int i=0;i<MAX_STORAGE;i++){
        if(storages[i].active == 0){
            storages[i].active = 1;
            storages[i].id = next_storage_id;
            storages[i].port = port;
            storages[i].fd = c->fd;
            c->storage_id = storages[i].id;
            storage = i;
            break;
        }
    }
    if(storage == -1){
        return send_error(c->fd, "ERR BAD_REQUEST\n");
    }

    char mess[MAX_CONTROL_LINE];
    sprintf(mess, "REGISTERED %d\n", next_storage_id++);
    if(send_all(c->fd, mess, strlen(mess)) != (ssize_t)strlen(mess)){
        perror("errore nella send");
        return -1;
    }
    return 0;
}

int remove_storage(Connessione* c){
    for(int i=0;i<MAX_STORAGE;i++){
        if(c->fd == storages[i].fd){
            //disattivo tutti i file associati a quello storage
            for(int j=0;j<MAX_FILES;j++){
                if(files[j].storage_id == storages[i].id){
                    files[j].active = 0;
                }
            }

            c->storage_id = -1;
            c->type = CONN_UNKNOWN;
            storages[i].active = 0;
            storages[i].id = -1;
            storages[i].fd = -1;
            storages[i].port = 0;
            c->len = 0;
            break;
        }
    }
    return send_error(c->fd, "ERR BAD_REQUEST\n");
}

int handle_stored(Connessione* c, char* args[], int num_args){

    if(num_args != 3){
        return remove_storage(c);
    }

    char* remote = args[1];
    if(parse_remote_name(remote) < 0){
        return remove_storage(c);
    }

    int size = parse_integer(args[2]);
    if(size < 0 || size > MAX_FILE_SIZE){
        return remove_storage(c);
    }

    int storage_id = -1;
    for(int i=0;i<MAX_STORAGE;i++){
        if(storages[i].active != 0 && storages[i].fd == c->fd){
            storage_id = storages[i].id;
            break;
        }
    }
    if(storage_id == -1){
        return remove_storage(c);
    }

    for(int i=0;i<MAX_FILES;i++){
        if(files[i].active == 0){
            files[i].active = 1;
            files[i].size = size;
            strcpy(files[i].name,remote);
            files[i].storage_id = storage_id;
            break;
        }
    }

    char mess[MAX_CONTROL_LINE];
    sprintf(mess, "ACK\n");
    if(send_all(c->fd, mess, strlen(mess)) != (ssize_t)strlen(mess)){
        perror("errore nella send");
        return -1;
    }

    return 0;
}

int process_command(Connessione* c, char* command){
    char* tokens[5];
    
    int num_args = 0;
    if((num_args = split_command_line(command, tokens, 5)) == -1){
        return send_error(c->fd, "ERR BAD_REQUEST\n");
    }
    
    if(set_connection(c, tokens[0]) < 0) 
        return send_error(c->fd,"ERR BAD_REQUEST\n");

    if(c->type == CONN_CLIENT){
        if(strcmp(tokens[0], "PUT") == 0){
            return handle_put(c, tokens, num_args);
        }else if(strcmp(tokens[0], "GET") == 0){
            return handle_get(c, tokens, num_args);
        }else if(strcmp(tokens[0], "LIST") == 0){
            return handle_list(c, num_args);
        }
    }else if(c->type == CONN_STORAGE){
        if(strcmp(tokens[0], "REGISTER") == 0){
            return handle_register(c, tokens, num_args);
        }else if(strcmp(tokens[0], "STORED") == 0){
            return handle_stored(c, tokens, num_args);
        }
    }else{
        return send_error(c->fd, "ERR BAD_REQUEST\n");
    }

    return 0;
}


int handle_message_control(Connessione* conn){
    /*
    operazioni in fila: faccio una recv di 512 byte - la lunghezza del buffer della connessione pieno, 
    controllo se c'è un \n nel messaggio ricevuto, se non c'è do errore,
    se c'è lo \n allora ho il messaggio, svuoto il buffer e riporto il contenuto dopo in cima,
    capendo il comando so con chi ho a che fare quindi setto il tipo di connessione,
    */
    ssize_t ret = recv(conn->fd,conn->buf + conn->len, MAX_CONTROL_LINE - conn->len, 0);
    if(ret <= 0) return -1;
    conn->len += (int)ret;

    char* car;
    while((car = memchr(conn->buf, '\n', conn->len)) != NULL){
        ssize_t len_msg = (ssize_t)(car - conn->buf);

        if(len_msg == 0 || conn->buf[len_msg-1] == '\r'){
            return send_error(conn->fd, "ERR BAD_REQUEST\n");
        }

        //messaggio pulito
        char cmd_line[len_msg + 1];
        memcpy(cmd_line, conn->buf, len_msg);
        cmd_line[len_msg] = '\0';

        memmove(conn->buf, (conn->buf + len_msg + 1), conn->len - (len_msg + 1));
        conn->len -= len_msg + 1;

        printf("Messaggio ricevuto: %s\n", cmd_line);

        if(process_command(conn, cmd_line) < 0){
            return -1;
        }
    }

    if(conn->len == MAX_CONTROL_LINE){
        return send_error(conn->fd, "ERR BAD_REQUEST\n");
    }

    return 0;
}

int main(int argc, char* argv[]){
    signal(SIGPIPE, SIG_IGN);

    //init delle strutture
    for(int i=0;i<MAX_CONN;i++){
        conn[i].fd = -1;
    }
    for(int i=0;i<MAX_STORAGE;i++){
        storages[i].active = 0;
    }
    for(int i=0;i<MAX_FILES;i++){
        files[i].active = 0;
    }

    int coordinator_port;
    if(argc != 2){
        fprintf(stderr,"Argomenti mancanti");
        exit(-1);
    }

    coordinator_port = parse_integer(argv[1]);
    if(coordinator_port < 0 || parse_port_number(coordinator_port) < 0){
        fprintf(stderr,"Numero di porta non valida\n");
        exit(-1);
    }

    struct sockaddr_in sv_addr,cl_addr;
    memset(&sv_addr,0,sizeof(sv_addr));
    int sd = socket(AF_INET,SOCK_STREAM | SOCK_NONBLOCK,0);
    if (sd == -1) {
        perror("Errore nella socket");
        exit(-1);
    }
    sv_addr.sin_family = AF_INET;
    sv_addr.sin_port = htons(coordinator_port);
    if(inet_pton(AF_INET,LOCALHOST,&sv_addr.sin_addr) <= 0){
        perror("Errore nella inet");
        exit(-1);
    }

    //setto SO_REUSEADDR per far ripartire i processi sulle stesse porte
    int opt = 1;
    if (setsockopt(sd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
        perror("setsockopt");
        exit(-1);
    }

    if(bind(sd,(struct sockaddr*)&sv_addr,sizeof(sv_addr)) == -1){
        perror("Errore nella bind");
        exit(-1);
    }

    if(listen(sd,5) == -1){
        perror("Errore nella listen");
        exit(-1);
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
            socklen_t length = sizeof(cl_addr);
            int new_sd = accept(sd, (struct sockaddr*)&cl_addr,&length);
            if(new_sd >= 0){
                if(add_conn(conn, new_sd) == 0){
                    FD_SET(new_sd, &master_set);
                    if(new_sd > max_sd) max_sd = new_sd;
                    printf("AGGIUNTA NUOVA CONNESSIONE\n");
                }else{
                    close(new_sd);
                }
            }
        }

        for(int i=0;i<MAX_CONN;i++){
            int fd = conn[i].fd;
            if(fd < 0 || !FD_ISSET(fd,&read_fds)) continue;

            if(handle_message_control(&conn[i]) < 0){
                //chiudo la connessione, DEVO TOGLIERLO DAL FD_SET
                FD_CLR(fd, &master_set);
                close(fd);
                if(conn[i].type == CONN_STORAGE){
                    remove_storage(&conn[i]);
                }
                conn[i].fd = -1;
                conn[i].storage_id = -1;
                conn[i].type = CONN_UNKNOWN;
                conn[i].len = 0;
            }
        }
       

    }

    close(sd);
    exit(0);
}