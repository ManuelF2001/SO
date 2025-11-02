//
// Created by manue on 08/04/2025.
//

#ifndef MESSAGE_H
#define MESSAGE_H


#define MSG_COMMAND_SIZE 384
#define MSG_FIFO_SIZE 128

typedef struct {
    char fifo_name[MSG_FIFO_SIZE];
    char action;                // 'a', 'c', 'd', 'l', 's', 'f'
    int id;                     // used for -c, -d, -l and PID Termination
    char keyword[128];          // used for -l, -s
    int n_proc;                 // optional for -s
    char title[201];            // for -a
    char authors[201];
    char year[5];
    char path[65];
} Message;


#endif //MESSAGE_H
