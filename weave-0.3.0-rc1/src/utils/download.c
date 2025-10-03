#include <stdio.h>
#include <curl/curl.h>
#include "weave/utils/download.h"

struct ProgressData {
    FILE *stream;
};

static size_t write_callback(void *ptr, size_t size, size_t nmemb, void *stream) {
    return fwrite(ptr, size, nmemb, (FILE *)stream);
}

static int progress_callback(void *p, curl_off_t dltotal, curl_off_t dlnow, curl_off_t ultotal, curl_off_t ulnow) {
    (void)p; (void)ultotal; (void)ulnow;
    if (dltotal <= 0) return 0;

    double fraction = (double)dlnow / (double)dltotal;
    int percent = (int)(fraction * 100.0);
    int width = 50;
    int hashes = (int)(fraction * width);
    
    fprintf(stderr, "\r[");
    for (int i = 0; i < width; ++i) {
        fprintf(stderr, "%c", (i < hashes) ? '#' : '-');
    }
    fprintf(stderr, "] %3d%%", percent);
    if (dlnow == dltotal) {
        fprintf(stderr, "\n");
    }
    return 0;
}

void download_init_global(void) {
    curl_global_init(CURL_GLOBAL_DEFAULT);
}

void download_cleanup_global(void) {
    curl_global_cleanup();
}

bool download_file(const char *url, const char *output_path) {
    CURL *curl = curl_easy_init();
    if (!curl) return false;

    FILE *outfile = fopen(output_path, "wb");
    if (!outfile) {
        curl_easy_cleanup(curl);
        return false;
    }

    printf("==> Downloading %s\n", url);
    
    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, outfile);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, progress_callback);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_FAILONERROR, 1L);

    CURLcode res = curl_easy_perform(curl);
    
    fclose(outfile);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        fprintf(stderr, "Error: Download failed: %s\n", curl_easy_strerror(res));
        remove(output_path);
        return false;
    }

    return true;
}
