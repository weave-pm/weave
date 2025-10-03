#ifndef WEAVE_DB_DATABASE_H
#define WEAVE_DB_DATABASE_H

#include <stdbool.h>
#include "weave/models.h"

typedef struct Database Database;

Database* db_open(const char* db_path);
void db_close(Database* db);

bool db_init_schema(Database* db);

bool db_add_package(Database* db, const Package* package);
bool db_remove_package(Database* db, const char* package_name);

Package* db_get_package_by_name(Database* db, const char* package_name);
Package** db_get_all_packages(Database* db, int* count);

char* db_find_owner(Database* db, const char* file_path);

#endif // WEAVE_DB_DATABASE_H
