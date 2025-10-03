#ifndef WEAVE_CORE_INSTALLER_H
#define WEAVE_CORE_INSTALLER_H

#include "weave/models.h"

Package* installer_install_package(Recipe *recipe, const char *build_dir);

#endif // WEAVE_CORE_INSTALLER_H
