#ifndef WEAVE_CORE_REMOVER_H
#define WEAVE_CORE_REMOVER_H

#include <stdbool.h>
#include "weave/db/database.h"

bool remover_remove_package(Database *db, const char *package_name);

#endif // WEAVE_CORE_REMOVER_H
