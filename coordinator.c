#include "utils.h"

int main(int argc, char* argv[]){
    int coordinator_port;
    if(argc < 2){
        perror("Argomenti mancanti");
        exit(EXIT_FAILURE);
    }

    coordinator_port = atoi(argv[1]);

    struct sockaddr_in sv_addr,cl_addr;
    memset(&sv_addr,0,sizeof(sv_addr));
    int sd = socket(AF_INET,SOCK_STREAM,0);
    sv_addr.sin_family = AF_INET;
    sv_addr.sin_port = htons(coordinator_port);
    if(inet_pton(AF_INET,LOCALHOST,&sv_addr.sin_addr) == -1){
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

    while (1){

        socklen_t length = sizeof(cl_addr);
        int new_sd = accept(sd,(struct sockaddr*)&cl_addr,&length);

        char control[BUFFER_SIZE], residuo[BUFFER_SIZE];

        int rec = recv_control(new_sd, control);

        int find = -1, len = 0,j = 0;
        for(int i=0;i<rec;i++){
            if(len != 0){
                residuo[j] = control[i];
                j++;
                continue;
            }
            if(control[i] == '\n'){
                find = 1;
                len = i;
            }
        }
        residuo[j] = '\0';

        control[len+1] = '\0'; 

        printf("Ricevuto dal client: %s",control);

        char* proto, *remote_name, *size;

        proto = strtok(control, " ");
        printf("%s \n", proto);

        char* split = strtok(NULL, " ");
        int num_arg = 1;
        for(int i=0; split != NULL; i++){
            split = strtok(NULL," ");
            num_arg++;
        }
        printf("%d\n", num_arg);

        if(strcmp(proto, "PUT") == 0){
            if(num_arg != 3){
                send_bad_request(new_sd);
            }
        }


    }
}