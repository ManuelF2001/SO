
//
// Created by manue on 08/04/2025.
//

// File: src/dserver.c
#include "../include/document.h"
#include "../include/message.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include <glib.h>
#include <dirent.h>

#define PIPE_NAME "/tmp/doc_pipe"

static GHashTable* doc_table;
static int doc_id_counter = 1;
static int max_cache_size;

void handle_index_request(Message* msg, int client_fd) {
    Document* doc = document_new(doc_id_counter, msg->title, msg->authors, msg->year, msg->path);
    g_hash_table_insert(doc_table, GINT_TO_POINTER(doc_id_counter), doc);
    dprintf(client_fd, "Document %d indexed\n", doc_id_counter);
    doc_id_counter++;
}

void handle_consult_request(Message* msg, int client_fd) {
    Document* doc = g_hash_table_lookup(doc_table, GINT_TO_POINTER(msg->id));
    if(doc) {
        dprintf(client_fd, "Title: %s\nAuthors: %s\nYear: %s\nPath: %s\n",
                doc->title, doc->authors, doc->year, doc->path);
    }
    else dprintf(client_fd, "Document not found\n");
}

void handle_delete_request(Message* msg, int client_fd) {
    if (g_hash_table_remove(doc_table, GINT_TO_POINTER(msg->id))) {
        dprintf(client_fd, "Index entry %d deleted\n", msg->id);
    } else {
        dprintf(client_fd, "Document not found\n");
    }
}

void handle_line_count_request(Message* msg, int client_fd) {
    Document* doc = g_hash_table_lookup(doc_table, GINT_TO_POINTER(msg->id));
    if (!doc) {
        dprintf(client_fd, "Document not found\n");
        return;
    }
    int pipefd[2];
    pipe(pipefd);
    if (fork() == 0) {
        dup2(pipefd[1], 1);
        close(pipefd[0]);
        execlp("grep", "grep", "-c", msg->keyword, doc->path, NULL);
        exit(1);
    }
    close(pipefd[1]);
    char result[64];
    read(pipefd[0], result, sizeof(result));
    dprintf(client_fd, "%s", result);
    close(pipefd[0]);
    wait(NULL);
}

void handle_search_request(Message* msg, int fd) {
    GList* keys = g_hash_table_get_keys(doc_table);
    int max_procs = msg->n_proc > 0 ? msg->n_proc : 1;
    int active_procs = 0;

    int pipefd[2];
    pipe(pipefd);

    for (GList* iter = keys; iter != NULL; iter = iter->next) {
        int doc_id = GPOINTER_TO_INT(iter->data);
        Document* doc = g_hash_table_lookup(doc_table, iter->data);

        while (active_procs >= max_procs) {
            wait(NULL);
            active_procs--;
        }

        pid_t pid = fork();
        if (pid == 0) {
            close(pipefd[0]);
            if (fork() == 0) {
                execlp("grep", "grep", "-q", msg->keyword, doc->path, NULL);
                _exit(2);
            }
            int status;
            wait(&status);
            if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
                dprintf(pipefd[1], "%d ", doc_id);
            }
            _exit(0);
        } else {
            active_procs++;
        }
    }

    while (active_procs-- > 0) wait(NULL);
    close(pipefd[1]);

    char buf[4096] = {0};
    int len = read(pipefd[0], buf, sizeof(buf) - 1);
    if (len >= 0) {
        buf[len] = '\0';
        dprintf(fd, "[%s]\n", buf);
    }
    close(pipefd[0]);
    g_list_free(keys);
}

void handle_shutdown_request(int fd) {
    dprintf(fd, "Server is shutting down\n");

    GList* keys = g_hash_table_get_keys(doc_table);
    GList* iter = keys;
    int copied = 0;

    while (iter && copied < max_cache_size) {
        int id = GPOINTER_TO_INT(iter->data);
        Document* doc = g_hash_table_lookup(doc_table, iter->data);

        if (doc) {
            char src_path[256], dst_path[256];
            snprintf(src_path, sizeof(src_path), "%s", doc->path);
            snprintf(dst_path, sizeof(dst_path), "Server_Cache/%d.txt", doc->id);

            int src_fd = open(src_path, O_RDONLY);
            int dst_fd = open(dst_path, O_WRONLY | O_CREAT | O_TRUNC, 0666);

            if (src_fd >= 0 && dst_fd >= 0) {
                char buffer[1024];
                int bytes;
                while ((bytes = read(src_fd, buffer, sizeof(buffer))) > 0) {
                    write(dst_fd, buffer, bytes);
                }
            }
            if (src_fd >= 0) close(src_fd);
            if (dst_fd >= 0) close(dst_fd);
            copied++;
        }
        iter = iter->next;
    }

    g_list_free(keys);
    exit(0);
}

void load_documents_from_cache() {
    DIR* dir = opendir("Server_Cache");
    if (!dir) return;
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type == DT_REG) {
            char full_path[512];
            snprintf(full_path, sizeof(full_path), "Server_Cache/%s", entry->d_name);
            Document* doc = document_new(doc_id_counter, "(Recovered)", "Unknown", "0000", full_path);
            g_hash_table_insert(doc_table, GINT_TO_POINTER(doc_id_counter), doc);
            doc_id_counter++;
        }
    }
    closedir(dir);
}


void process_request(Message* msg) {
    if (fork() == 0) {
        int client_fd = open(msg->fifo_name, O_WRONLY);
        if (client_fd < 0) exit(EXIT_FAILURE);
        switch (msg->action) {
            //case 'a': handle_index_request(msg, client_fd); break;
            //case 'c': handle_consult_request(msg, client_fd); break;
            //case 'd': handle_delete_request(msg, client_fd); break;
            case 'l': handle_line_count_request(msg, client_fd); break;
            case 's': handle_search_request(msg, client_fd); break;
            //case 'f': handle_shutdown_request(client_fd); break;
            default: dprintf(client_fd, "Unknown action\n"); break;
        }
        close(client_fd);

        // Notify parent about termination
        Message term_msg;
        memset(&term_msg, 0, sizeof(Message));
        term_msg.action = 'x';
        term_msg.id = getpid();

        int fifo_fd = open(PIPE_NAME, O_WRONLY);
        if (fifo_fd != -1) {
            write(fifo_fd, &term_msg, sizeof(Message));
            close(fifo_fd);
        }
        exit(0);
    }
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <document_folder> <cache_size>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    max_cache_size = atoi(argv[2]);
    doc_table = g_hash_table_new_full(g_direct_hash, g_direct_equal, NULL, (GDestroyNotify)document_free);
    load_documents_from_cache();

    mkfifo(PIPE_NAME, 0666);
    int fifo = open(PIPE_NAME, O_RDONLY);
    int fifo_w = open(PIPE_NAME, O_WRONLY);

    while (1) {
        Message msg;
        int n_read = read(fifo, &msg, sizeof(Message));
        //printf("ola\n");
        if (n_read > 0) {
            if (msg.action == 'x') {
                waitpid(msg.id, NULL, 0); // Reap the child
            } else {
                int client_fd = open(msg.fifo_name, O_WRONLY);
                if (client_fd < 0) exit(EXIT_FAILURE);
                switch (msg.action) {
                    case 'a': handle_index_request(&msg, client_fd); break;
                    case 'c': handle_consult_request(&msg, client_fd); break;
                    case 'd': handle_delete_request(&msg, client_fd); break;
                    case 'l': process_request(&msg); break;
                    case 's': process_request(&msg); break;
                    case 'f': handle_shutdown_request(client_fd); break;
                    default: dprintf(client_fd, "Unknown action\n"); break;
                }
                close(client_fd);
            }
        }
    }

    close(fifo);
    unlink(PIPE_NAME);
    return 0;
}
