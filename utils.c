#include "utils.h"
#include <stdio.h>
#include <sys/socket.h>
#include <stddef.h>
#include <netinet/in.h>
#include <stdlib.h>

#ifndef UTILS_H
#define UTILS_H

void connInit(ConnBuf* c, int fd){
    c->fd = fd;
    c->len = 0; //byte nel buffer letti
    c->pos = 0; //byte nel buffer consumati (es. ho letto un comando intero con \n)
}

int conn_read_line(ConnBuf* c, char* buf, int size){

    while(1){
        int disp = c->len - c->pos; //disponibili da leggere
        char* start = c->buf + c->pos; //da dove posso leggere
        char* car = memchr(start, '\n', disp); //riferimento al carattere di \n
        //questo si fa quando si ha qualcosa nel buffer ancora da leggere (tipo se mi arrivano più comandi nel buffer contemporaneamente)
        if(car != NULL){
            int len = car - start;

            if(len == 0 || len+1 > MAX_CONTROL_LINE || len>=size || memchr(start, '\r', len) != NULL){
                return -1;
            }

            memcpy(buf, start, len);
            buf[len] = '\0';

            c->pos += len + 1;
            if(c->pos == c->len){
                c->pos = 0;
                c->len = 0;
            }

            return 0;
        }

        if(disp >= MAX_CONTROL_LINE){
            return -1;
        }

        if(c->pos > 0){
            //compatto il buffer perchè ho letto roba
            memmove(c->buf,start, disp);
            c->pos = 0;
            c->len = disp;
        }

        int ret = recv(c->fd, c->buf + c->len, MAX_CONTROL_LINE - c->len, 0);
        if(ret <= 0) return -2;

        c->len += ret;
    }
}

int conn_read_rest(ConnBuf* c, char* buf, int size){
    //sono presenti dati nel buffer ancora non letti
    if(c->pos < c->len){
       int len = size;
       if(len > c->len - c->pos){
            len = c->len - c->pos;
       }
       memcpy(buf, c->buf + c->pos, len);
       c->pos += len;
       if(c->pos == c->len){
            c->pos = 0;
            c->len = 0;
       }
       return len;
    }

    int ret = recv(c->fd, buf, size, 0);
    if(ret <= 0)return -1;
    return ret;
}


ssize_t send_all(int sd, const void* buf, size_t len){
    size_t sent = 0;
    while(sent < len){
        ssize_t n = send(sd, (const char*)buf + sent, len-sent, 0);
        if(n <= 0){
            perror("errore nella send");
            return -1;
        }
        sent += n;
    }
    return sent;
}


int reg_control(const char* reg, const char* str){
    regex_t regex;
    if(regcomp(&regex,reg,REG_EXTENDED) != 0){
        perror("Regex non creata");
        return -1;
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


int split_command_line(char* command, char* tokens[], int max){
    if(strlen(command) == 0 || command[0] == ' '){
        return -1;
    }

    char* car = command;
    int num_arg = 0;
    while(1){
        if(num_arg >= max) return -1;

        tokens[num_arg++] = car;

        char* sp = strchr(car, ' ');
        if(sp == NULL) break;

        if(*(sp + 1) == ' ' || *(sp + 1) == '\0') return -1;
        *(sp) = '\0';
        car = sp+1;
    }

    return num_arg;
}

int parse_remote_name(const char* remote){

    if(remote == NULL){
        return -1;
    }

    if(strlen(remote) > 64 || strlen(remote) <1){
        return -1;
    }

    if(strcmp(remote, ".") == 0 || strstr(remote,"..") != NULL){
        return -1;
    }

    if(strlen(remote) >= 5 && strcmp(remote + strlen(remote) -5, ".part") == 0){
        return -1;
    }
   
    for(int i=0;i<(int)strlen(remote);i++){
        char c = remote[i];
        if( (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_')
            continue;
        else return -1;
    }

    return 0;
}

int parse_port_number(int port){
    if(port > MAX_PORT || port < 1){
        return -1;
    }
    return 0;
}

int recv_control_message(int fd, char* buf){

    ssize_t got = 0;

    while(1){
        ssize_t ret = recv(fd, buf + got, MAX_CONTROL_LINE - got, 0);
        if(ret <= 0) return -1;
        got += ret;
        char* car;
        if((car = memchr(buf, '\n', got)) != NULL){
            int len = car - buf;
            buf[len] = '\0';
            return 0;
        }
        
        if(got >= MAX_CONTROL_LINE){
            return -1;
        }
    }
    
}

int parse_integer(char n[]){
    for(int i=0;i<(int)strlen(n);i++){
        if(n[i] < '0' || n[i] > '9'){
            return -1;
        }
    }
    return atoi(n);
}

#endif