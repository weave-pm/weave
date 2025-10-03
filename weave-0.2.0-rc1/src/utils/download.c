#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <curl/curl.h>

#include "weave/utils/download.h"

static int progress_callback(void *clientp,
                             curl_off_t dltotal,
                             curl_off_t dlnow,
                             curl_off_t ultotal,
                             curl_off_t ulnow)
{
    if (dltotal <= 0) {
        return 0;
    }

    double percent = (double)dlnow / (double)dltotal * 100.0;
    int bar_width = 50;
    int filled_len = bar_width * percent / 100;
    
    printf("\r  Progress: [");
    for (int i = 0; i < bar_width; ++i) {
        if (i < filled_len) {
            printf("#");
        } else {
            printf("-");
        }
    }
    printf("] %.1f%%", percent);
    fflush(stdout);
    return 0;
}

void download_global_init(void) {
    curl_global_init(CURL_GLOBAL_DEFAULT);
}

void download_global_cleanup(void) {
    curl_global_cleanup();
}

bool download_file(const char *url, const char *dest_path) {
    CURL *curl_handle;
    FILE *dest_file;
    CURLcode res;
    bool success = false;

    curl_handle = curl_easy_init();
    if (!curl_handle) {
        fprintf(stderr, "Error: curl_easy_init() failed.\n");
        return false;
    }

    dest_file = fopen(dest_path, "wb");
    if (!dest_file) {
        fprintf(stderr, "Error: Could not open destination file %s for writing.\n", dest_path);
        curl_easy_cleanup(curl_handle);
        return false;
    }

    printf("Downloading source from %s...\n", url);

    curl_easy_setopt(curl_handle, CURLOPT_URL, url);
    curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA, (void *)dest_file);
    curl_easy_setopt(curl_handle, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(curl_handle, CURLOPT_PROGRESSFUNCTION, progress_callback);
    curl_easy_setopt(curl_handle, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl_handle, CURLOPT_FAILONERROR, 1L);

    res = curl_easy_perform(curl_handle);
    printf("\n");

    if (res == CURLE_OK) {
        success = true;
    } else {
        fprintf(stderr, "Error: Download failed: %s\n", curl_easy_strerror(res));
        success = false;
    }
    
    fclose(dest_file);
    curl_easy_cleanup(curl_handle);

    if (!success) {
        remove(dest_path);
    }

    return success;
}
