#include "utils.h"
#include <stdio.h>
#include <sys/socket.h>
#include <stddef.h>
#include <netinet/in.h>
#include <stdlib.h>


size_t send_all(int sd, const void* buf, size_t len){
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

        if(*(sp + 1) == ' ') return -1;
        *(sp) = '\0';
        car = sp+1;        
    }

    return num_arg;
}

int parse_remote_name(const char* remote){

    if(strcmp(remote, ".") == 0){
        return -1;
    }

    if(reg_control("[A-Za-z0-9._-]+", remote)!= 0 || reg_control("\\.part$", remote) == 0 ){
        return -1;
    }

    if(strstr(remote, "..") != NULL){
        return -1;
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