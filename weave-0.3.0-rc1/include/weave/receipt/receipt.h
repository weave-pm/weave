#ifndef WEAVE_RECEIPT_RECEIPT_H
#define WEAVE_RECEIPT_RECEIPT_H

#include <stdbool.h>
#include "weave/models.h"

bool receipt_save(const Package* package);
Package* receipt_load(const char* package_name);
bool receipt_delete(const char* package_name);
bool receipt_exists(const char* package_name);
char** receipt_list_all(int* count);

#endif // WEAVE_RECEIPT_RECEIPT_H
