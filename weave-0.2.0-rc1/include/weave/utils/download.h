#ifndef WEAVE_UTILS_DOWNLOAD_H
#define WEAVE_UTILS_DOWNLOAD_H

#include <stdbool.h>

void download_global_init(void);
void download_global_cleanup(void);

bool download_file(const char *url, const char *dest_path);

#endif // WEAVE_UTILS_DOWNLOAD_H
