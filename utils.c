#include "utils.h"
#include <stdio.h>
#include <sys/socket.h>
#include <stddef.h>
#include <netinet/in.h>
#include <stdlib.h>


ssize_t send_all(int sd, const void* buf, size_t len){
    size_t sent = 0;
    while(sent < len){
        ssize_t n = send(sd, (const char*)buf + sent, len-sent, 0);
        if(n <= 0){
            perror("errore nella send");
            exit(EXIT_FAILURE);
        }
        sent += n;
    }
    return sent;
}

ssize_t recv_all(int sd, void* buf, size_t len){
    size_t got = 0;
    while(got < len){
        ssize_t n = recv(sd, (char*)buf + got, len-got, 0);
        if(n < 0){
            perror("errore nella send");
            exit(EXIT_FAILURE);
        }
        got += n;
    }
    return got;
}

ssize_t send_control(int sd, const void* buf, size_t len){
    size_t sent = 0;
    while(sent < len){
        ssize_t n = send(sd, (const char*)buf + sent, len-sent, 0);
        if(n <= 0){
            perror("errore nella send");
            exit(EXIT_FAILURE);
        }
        sent += n;
    }    
    return sent;
}

ssize_t recv_control(int sd, void* buf){
    size_t got = 0;
    char* p = (char*)buf;
    while(got < MAX_CONTROL){
        ssize_t n = recv(sd, (char*)buf + got, MAX_CONTROL-got, 0);
        if(n == 0){
            break;
        }
        if(n < 0){
            perror("errore nella send");
            exit(EXIT_FAILURE);
        }
        for(size_t i = got; i< got + n; i++){
            if(p[i] == '\n'){
                return got + n;
            }
        }
        got += n;
    }
    return got;
}

int reg_control(const char* reg, const char* str){
    regex_t regex;
    if(regcomp(&regex,reg,REG_EXTENDED) != 0){
        perror("Regex non creata");
        exit(EXIT_FAILURE);
    }

    int ret = regexec(&regex, str, 0,NULL,0);
    return ret;
}

int check_port(int port){
    if(port < 1 || port > MAX_PORT){
        return -1;
    }
    return 0;
}

ssize_t send_bad_request(int sd){
    const char buf[] = "ERR BAD_REQUEST\n";
    int ret = send_all(sd,buf,strlen(buf));
    return ret;
}