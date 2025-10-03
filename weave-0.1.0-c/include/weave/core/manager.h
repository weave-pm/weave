#ifndef WEAVE_CORE_MANAGER_H
#define WEAVE_CORE_MANAGER_H

#include <stdbool.h>

typedef struct WeaveManager WeaveManager;

WeaveManager* weave_manager_new(void);

bool weave_manager_install_package(WeaveManager* manager, const char* package_name);

void weave_manager_free(WeaveManager* manager);

#endif // WEAVE_CORE_MANAGER_H
