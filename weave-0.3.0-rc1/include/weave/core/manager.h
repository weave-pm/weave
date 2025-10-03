#ifndef WEAVE_CORE_MANAGER_H
#define WEAVE_CORE_MANAGER_H

#include <stdbool.h>

typedef struct WeaveManager WeaveManager;

WeaveManager* manager_new(void);
void manager_free(WeaveManager* manager);

bool manager_install(WeaveManager* manager, const char* package_name);
bool manager_remove(WeaveManager* manager, const char* package_name);
void manager_list(WeaveManager* manager);
void manager_scan(WeaveManager* manager);

#endif // WEAVE_CORE_MANAGER_H
