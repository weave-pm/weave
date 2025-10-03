#ifndef WEAVE_CORE_INSTALLER_H
#define WEAVE_CORE_INSTALLER_H

#include "weave/models.h"

Package* installer_run(const Recipe* recipe, const char* work_dir, const char* install_prefix);

#endif // WEAVE_CORE_INSTALLER_H
