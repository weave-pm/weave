#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <jansson.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>

#include "weave/receipt/receipt.h"
#include "weave/models.h"

static const char* RECEIPT_DIR = "/var/lib/weave/receipts";

static void ensure_receipt_dir_exists() {
    struct stat st;
    if (stat(RECEIPT_DIR, &st) != 0) {
        if (mkdir(RECEIPT_DIR, 0755) != 0 && errno != EEXIST) {
            perror("mkdir failed for receipts directory");
        }
    }
}

static char* get_receipt_path(const char* package_name) {
    size_t len = strlen(RECEIPT_DIR) + strlen(package_name) + 7;
    char *path = malloc(len);
    if (path) {
        snprintf(path, len, "%s/%s.json", RECEIPT_DIR, package_name);
    }
    return path;
}

bool receipt_save(const Package* package) {
    ensure_receipt_dir_exists();
    char *path = get_receipt_path(package->name);
    if (!path) return false;

    json_t *root = json_object();
    json_object_set_new(root, "name", json_string(package->name));
    json_object_set_new(root, "version", json_string(package->version));
    json_object_set_new(root, "install_date", json_integer(package->install_date));
    json_object_set_new(root, "origin", json_string(package->origin == PKG_ORIGIN_WEAVE ? "weave" : "discovered"));

    json_t *files_array = json_array();
    for (int i = 0; i < package->file_count; ++i) {
        json_array_append_new(files_array, json_string(package->files[i]));
    }
    json_object_set_new(root, "files", files_array);

    bool success = (json_dump_file(root, path, JSON_INDENT(2)) == 0);
    if (!success) {
        fprintf(stderr, "Error: Failed to write receipt file to %s\n", path);
    }

    json_decref(root);
    free(path);
    return success;
}

Package* receipt_load(const char* package_name) {
    char *path = get_receipt_path(package_name);
    if (!path) return NULL;

    json_error_t error;
    json_t *root = json_load_file(path, 0, &error);
    free(path);

    if (!root) {
        return NULL;
    }

    Package *pkg = calloc(1, sizeof(Package));
    if (!pkg) { json_decref(root); return NULL; }

    json_t *files_array = json_object_get(root, "files");
    const char *name_str = json_string_value(json_object_get(root, "name"));
    const char *version_str = json_string_value(json_object_get(root, "version"));
    const char *origin_str = json_string_value(json_object_get(root, "origin"));

    if (name_str) pkg->name = strdup(name_str);
    if (version_str) pkg->version = strdup(version_str);
    pkg->install_date = json_integer_value(json_object_get(root, "install_date"));
    if (origin_str) pkg->origin = (strcmp(origin_str, "weave") == 0) ? PKG_ORIGIN_WEAVE : PKG_ORIGIN_DISCOVERED;
    
    pkg->file_count = json_array_size(files_array);
    if (pkg->file_count > 0) {
        pkg->files = malloc(pkg->file_count * sizeof(char*));
        if (pkg->files) {
            for (int i = 0; i < pkg->file_count; ++i) {
                const char* file_str = json_string_value(json_array_get(files_array, i));
                pkg->files[i] = file_str ? strdup(file_str) : NULL;
            }
        }
    }

    json_decref(root);
    return pkg;
}

bool receipt_delete(const char* package_name) {
    char *path = get_receipt_path(package_name);
    if (!path) return false;
    int result = remove(path);
    free(path);
    return result == 0;
}

bool receipt_exists(const char* package_name) {
    char *path = get_receipt_path(package_name);
    if (!path) return false;
    struct stat buffer;
    bool exists = (stat(path, &buffer) == 0);
    free(path);
    return exists;
}

char** receipt_list_all(int* count) {
    *count = 0;
    DIR *d = opendir(RECEIPT_DIR);
    if (!d) return NULL;

    struct dirent *dir;
    char **list = NULL;
    size_t capacity = 0;

    while ((dir = readdir(d)) != NULL) {
        if (strstr(dir->d_name, ".json")) {
            if (*count >= (int)capacity) {
                capacity = (capacity == 0) ? 16 : capacity * 2;
                list = realloc(list, capacity * sizeof(char*));
            }
            if (list) {
                char *name = strdup(dir->d_name);
                if (name) {
                    *strrchr(name, '.') = '\0';
                    list[*count] = name;
                    (*count)++;
                }
            }
        }
    }
    closedir(d);
    return list;
}
