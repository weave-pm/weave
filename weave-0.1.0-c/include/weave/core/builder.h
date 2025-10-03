#ifndef WEAVE_CORE_BUILDER_H
#define WEAVE_CORE_BUILDER_H

#include <stdbool.h>
#include "weave/models.h"

bool builder_build_package(Recipe *recipe, const char *source_dir);

#endif // WEAVE_CORE_BUILDER_H
