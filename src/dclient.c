//
// Created by manue on 08/04/2025.
//
#include "../include/message.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

#define SERVER_PIPE "/tmp/doc_pipe"
#define BUFF_SIZE 512


int main(int argc, char* argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <options>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    char client_fifo[MSG_FIFO_SIZE];
    snprintf(client_fifo, sizeof(client_fifo), "/tmp/client_%d", getpid());
    mkfifo(client_fifo, 0666);

    Message msg = {0};
    strncpy(msg.fifo_name, client_fifo, MSG_FIFO_SIZE);

    if (strcmp(argv[1], "-a") == 0 && argc == 6) {
        msg.action = 'a';
        strncpy(msg.title, argv[2], 200);
        strncpy(msg.authors, argv[3], 200);
        strncpy(msg.year, argv[4], 4);
        strncpy(msg.path, argv[5], 64);
    } else if (strcmp(argv[1], "-c") == 0 && argc == 3) {
        msg.action = 'c';
        msg.id = atoi(argv[2]);
    } else if (strcmp(argv[1], "-d") == 0 && argc == 3) {
        msg.action = 'd';
        msg.id = atoi(argv[2]);
    } else if (strcmp(argv[1], "-l") == 0 && argc == 4) {
        msg.action = 'l';
        msg.id = atoi(argv[2]);
        strncpy(msg.keyword, argv[3], 127);
    } else if (strcmp(argv[1], "-s") == 0 && (argc == 3 || argc == 4)) {
        msg.action = 's';
        strncpy(msg.keyword, argv[2], 127);
        if (argc == 4) msg.n_proc = atoi(argv[3]);
    } else if (strcmp(argv[1], "-f") == 0) {
        msg.action = 'f';
    } else {
        fprintf(stderr, "Invalid command\n");
        unlink(client_fifo);
        return 1;
    }

    int fifo_w = open(SERVER_PIPE, O_WRONLY);
    write(fifo_w, &msg, sizeof(Message));
    close(fifo_w);

    int fifo_r = open(client_fifo, O_RDONLY);
    char buffer[BUFF_SIZE];
    int n_read;
    while ((n_read = read(fifo_r, buffer, BUFF_SIZE)) > 0) {
        write(1, buffer, n_read);
    }
    close(fifo_r);
    unlink(client_fifo);

    return 0;
}