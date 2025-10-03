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
#include "weave/core/installer.h"
#include "weave/utils/system.h"

typedef struct { char **files; int count; size_t capacity; const char *prefix; } FileList;
static FileList *g_file_list;

static int scan_callback(const char *fpath, const struct stat *sb, int type) {
    (void)sb; 
    if (type == FTW_F || type == FTW_SL) {
        if ((size_t)g_file_list->count >= g_file_list->capacity) {
            g_file_list->capacity = (g_file_list->capacity == 0) ? 64 : g_file_list->capacity * 2;
            g_file_list->files = realloc(g_file_list->files, g_file_list->capacity * sizeof(char *));
        }
        if (g_file_list->files) {
            // Correctly construct the final path by prepending "/" to the relative path
            g_file_list->files[g_file_list->count++] = strdup(fpath + strlen(g_file_list->prefix));
        }
    }
    return 0;
}

static char** scan_staged_directory(const char *dir, int *count) {
    FileList list = {0};
    list.prefix = dir;
    g_file_list = &list;
    // Scan from the base staging directory
    if (ftw(dir, scan_callback, 20) != 0) { 
        perror("ftw");
        g_file_list = NULL; 
        for(int i = 0; i < list.count; i++) free(list.files[i]);
        free(list.files);
        return NULL;
    }
    g_file_list = NULL; 
    *count = list.count; 
    return list.files;
}

static bool deploy_from_staging(const char* staging_dir) {
    printf("==> Deploying files to system root...\n");
    // The correct idiom to merge directories: cp -a /source/. /destination/
    char cmd[4096];
    snprintf(cmd, sizeof(cmd), "cp -a %s/. /", staging_dir);
    
    const char *const argv[] = {"/bin/sh", "-c", cmd, NULL};
    CommandResult res = system_run(argv, NULL);
    bool ok = (res.exit_code == 0);
    if (!ok) {
        fprintf(stderr, "Error: Failed to deploy files.\n%s\n", res.err);
    } else {
        printf("==> Deployment successful.\n");
    }
    system_free_result(&res); 
    return ok;
}

Package* installer_run(const Recipe* recipe, const char *work_dir, const char* install_prefix) {
    char staging_dir[1024];
    snprintf(staging_dir, sizeof(staging_dir), "/tmp/weave-staging-%s", recipe->info.name);
    
    char cmd[2048];
    snprintf(cmd, sizeof(cmd), "rm -rf %s && mkdir -p %s", staging_dir, staging_dir);
    system(cmd);
    
    printf("==> Staging installation for %s to %s\n", recipe->info.name, staging_dir);
    
    for (int i = 0; i < recipe->install.step_count; ++i) {
        char full_command[4096];
        snprintf(full_command, sizeof(full_command), "DESTDIR=%s PREFIX=%s %s", 
                 staging_dir, install_prefix, recipe->install.steps[i].command);

        printf("==> Executing staging step: %s\n", recipe->install.steps[i].command);
        const char *const argv[] = {"/bin/sh", "-c", full_command, NULL};
        
        CommandResult res = system_run(argv, work_dir);
        if (res.out && strlen(res.out) > 0) fputs(res.out, stdout);
        if (res.err && strlen(res.err) > 0) fputs(res.err, stderr);
        
        bool success = (res.exit_code == 0);
        system_free_result(&res);
        if (!success) { fprintf(stderr, "Error: Staging installation failed.\n"); return NULL; }
    }
    
    // Scan from the BASE staging directory, not a subdirectory
    int file_count = 0;
    char **files = scan_staged_directory(staging_dir, &file_count);
    if (!files || file_count == 0) { fprintf(stderr, "Error: No files were staged for installation.\n"); return NULL; }
    printf("==> Found %d files to install.\n", file_count);
    
    // Deploy from the BASE staging directory
    if (!deploy_from_staging(staging_dir)) { 
        for(int i = 0; i < file_count; i++) free(files[i]); 
        free(files); 
        return NULL; 
    }
    
    Package *pkg = calloc(1, sizeof(Package));
    pkg->name = strdup(recipe->info.name);
    pkg->version = strdup(recipe->info.version);
    pkg->files = files; 
    pkg->file_count = file_count;
    pkg->install_date = time(NULL); 
    pkg->origin = PKG_ORIGIN_WEAVE;

    snprintf(cmd, sizeof(cmd), "rm -rf %s", staging_dir);
    system(cmd);
    
    return pkg;
}
