//
// Created by manue on 08/04/2025.
//
#ifndef DOCUMENT_H
#define DOCUMENT_H
#include <glib.h>
typedef struct {
    int id;
    char title[201];
    char authors[201];
    char year[5];
    char path[65];
} Document;

Document* document_new(int id, const char* title, const char* authors, const char* year, const char* path);
void document_free(Document* doc);
void document_print(Document* doc);
#endif //DOCUMENT_H
