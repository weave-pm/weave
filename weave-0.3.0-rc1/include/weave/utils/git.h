#ifndef WEAVE_UTILS_GIT_H
#define WEAVE_UTILS_GIT_H

#include <stdbool.h>

bool git_update_repo(const char* repo_url, const char* local_path);

#endif // WEAVE_UTILS_GIT_H
