#ifndef WEAVE_CORE_BUILDER_H
#define WEAVE_CORE_BUILDER_H

#include <stdbool.h>
#include "weave/models.h"

char* builder_prepare_build_directory(const Recipe* recipe, const char *source_dir);

bool builder_run(const Recipe* recipe, const char *source_dir, const char* work_dir);

#endif // WEAVE_CORE_BUILDER_H
