#ifndef WEAVE_CORE_MANAGER_H
#define WEAVE_CORE_MANAGER_H

#include <stdbool.h>

typedef struct WeaveManager WeaveManager;

WeaveManager* weave_manager_new(void);
void weave_manager_free(WeaveManager* manager);

bool weave_manager_install_package(WeaveManager* manager, const char* package_name);
bool weave_manager_remove_package(WeaveManager* manager, const char* package_name);
void weave_manager_list_packages(WeaveManager* manager);
void weave_manager_scan_system(WeaveManager* manager);

#endif // WEAVE_CORE_MANAGER_H
