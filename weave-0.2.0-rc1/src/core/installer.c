#define _XOPEN_SOURCE 500
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ftw.h>
#include <unistd.h>
#include <time.h>
#include <stdint.h>
#include <sys/stat.h>
#include <errno.h>

#include "weave/core/installer.h"
#include "weave/utils/system.h"

typedef struct {
    char **files;
    int count;
    size_t capacity;
    const char *strip_prefix;
} FileList;

static FileList *g_file_list;

static int scan_callback(const char *fpath, const struct stat *sb, int typeflag) {
    (void)sb; 

    if (typeflag == FTW_F || typeflag == FTW_SL) {
        if (g_file_list->count >= (int)g_file_list->capacity) {
            g_file_list->capacity = (g_file_list->capacity == 0) ? 64 : g_file_list->capacity * 2;
            g_file_list->files = realloc(g_file_list->files, g_file_list->capacity * sizeof(char *));
            if (!g_file_list->files) {
                perror("realloc"); return -1;
            }
        }
        const char *relative_path = fpath + strlen(g_file_list->strip_prefix);
        g_file_list->files[g_file_list->count++] = strdup(relative_path);
    }
    return 0;
}

static char** scan_staged_files(const char *staging_dir, int *file_count) {
    FileList list = {0};
    list.strip_prefix = staging_dir;
    g_file_list = &list;

    if (ftw(staging_dir, scan_callback, 20) == -1) {
        perror("ftw"); g_file_list = NULL;
        for(int i = 0; i < list.count; i++) free(list.files[i]);
        free(list.files); return NULL;
    }
    
    g_file_list = NULL; *file_count = list.count; return list.files;
}

static bool deploy_staged_files(const char* staging_dir) {
    printf("==> Deploying staged files to system root...\n");
    char command[4096];
    snprintf(command, sizeof(command), "cp -a %s/. /", staging_dir);
    const char *const argv[] = {"/bin/sh", "-c", command, NULL};
    CommandResult result = run_command(argv, NULL);
    bool success = result.success;
    if (!success) {
        fprintf(stderr, "Error: Failed to deploy files.\n%s\n", result.err);
    } else {
        printf("==> Deployment successful.\n");
    }
    free_command_result(&result); return success;
}

Package* installer_run(const Recipe* recipe, const char *work_dir) {
    char staging_dir[1024];
    snprintf(staging_dir, sizeof(staging_dir), "/tmp/weave-staging-%s", recipe->info.name);
    
    char command[2048];
    snprintf(command, sizeof(command), "rm -rf %s && mkdir -p %s", staging_dir, staging_dir);
    if (system(command) != 0) { fprintf(stderr, "Error: Failed to prepare staging directory.\n"); return NULL; }
    
    printf("==> Staging installation for %s to %s\n", recipe->info.name, staging_dir);
    
    for (int i = 0; i < recipe->install.step_count; ++i) {
        snprintf(command, sizeof(command), "DESTDIR=%s %s", staging_dir, recipe->install.steps[i].command);
        const char *const argv[] = {"/bin/sh", "-c", command, NULL};
        
        printf("==> Executing staging step: %s\n", command);
        CommandResult result = run_command(argv, work_dir);
        if (result.out && strlen(result.out) > 0) fputs(result.out, stdout);
        if (result.err && strlen(result.err) > 0) fputs(result.err, stderr);
        
        bool success = result.success;
        free_command_result(&result);
        if (!success) { fprintf(stderr, "Error: Staging installation failed.\n"); return NULL; }
    }
    
    printf("==> Staging complete. Scanning for installed files.\n");
    int file_count = 0;
    char **files = scan_staged_files(staging_dir, &file_count);
    if (!files && file_count == 0) { fprintf(stderr, "Error: Failed to scan staged files, or no files were installed.\n"); return NULL; }
    printf("==> Found %d files to install.\n", file_count);
    
    if (!deploy_staged_files(staging_dir)) { for(int i = 0; i < file_count; i++) free(files[i]); free(files); return NULL; }
    
    Package *pkg = calloc(1, sizeof(Package));
    if (!pkg) { for(int i = 0; i < file_count; i++) free(files[i]); free(files); return NULL; }
    
    pkg->name = strdup(recipe->info.name);
    pkg->version = strdup(recipe->info.version);
    pkg->files = files;
    pkg->file_count = file_count;
    pkg->install_date = time(NULL);
    pkg->origin = PKG_ORIGIN_WEAVE;

    snprintf(command, sizeof(command), "rm -rf %s", staging_dir);
    system(command);
    
    return pkg;
}
