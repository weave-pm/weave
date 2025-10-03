#ifndef WEAVE_DB_DATABASE_H
#define WEAVE_DB_DATABASE_H

#include <stdbool.h>
#include "weave/models.h"

typedef struct Database Database;

Database* db_open(const char* db_path);

void db_close(Database* db);

bool db_init_schema(Database* db);

bool db_save_package(Database* db, const Package* package);

Package* db_load_package(Database* db, const char* package_name);

bool db_is_package_installed(Database* db, const char* package_name);

#endif // WEAVE_DB_DATABASE_H
