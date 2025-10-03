#ifndef WEAVE_UTILS_DOWNLOAD_H
#define WEAVE_UTILS_DOWNLOAD_H

#include <stdbool.h>

void download_init_global(void);
void download_cleanup_global(void);

bool download_file(const char *url, const char *output_path);

#endif // WEAVE_UTILS_DOWNLOAD_H
