#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <archive.h>
#include <archive_entry.h>

#include "weave/utils/archive.h"

bool archive_extract(const char *source_path, const char *dest_dir) {
    struct archive *a;
    struct archive *ext;
    struct archive_entry *entry;
    int flags;
    int r;

    a = archive_read_new();
    archive_read_support_format_all(a);
    archive_read_support_filter_all(a);

    ext = archive_write_disk_new();
    flags = ARCHIVE_EXTRACT_TIME | ARCHIVE_EXTRACT_PERM | ARCHIVE_EXTRACT_ACL | ARCHIVE_EXTRACT_FFLAGS;
    archive_write_disk_set_options(ext, flags);
    archive_write_disk_set_standard_lookup(ext);

    printf("==> Extracting %s\n", source_path);

    if ((r = archive_read_open_filename(a, source_path, 10240))) {
        fprintf(stderr, "Error: Could not open archive '%s': %s\n", source_path, archive_error_string(a));
        archive_read_free(a);
        archive_write_free(ext);
        return false;
    }
    
    bool success = true;
    for (;;) {
        r = archive_read_next_header(a, &entry);
        if (r == ARCHIVE_EOF) break;
        if (r < ARCHIVE_OK) fprintf(stderr, "Warning: %s\n", archive_error_string(a));
        if (r < ARCHIVE_WARN) { success = false; break; }

        char dest_path[4096];
        snprintf(dest_path, sizeof(dest_path), "%s/%s", dest_dir, archive_entry_pathname(entry));
        archive_entry_set_pathname(entry, dest_path);
        
        r = archive_write_header(ext, entry);
        if (r < ARCHIVE_OK) {
            fprintf(stderr, "Error: %s\n", archive_error_string(ext));
            success = false;
        } else if (archive_entry_size(entry) > 0) {
            const void *buff;
            size_t size;
            la_int64_t offset;
            while ((r = archive_read_data_block(a, &buff, &size, &offset)) != ARCHIVE_EOF) {
                if (r < ARCHIVE_OK) { 
                    fprintf(stderr, "Error: %s\n", archive_error_string(a));
                    success = false; break;
                }
                if (archive_write_data_block(ext, buff, size, offset) < ARCHIVE_OK) {
                    fprintf(stderr, "Error: %s\n", archive_error_string(ext));
                    success = false; break;
                }
            }
        }
        if (!success) break;
        archive_write_finish_entry(ext);
    }
    
    archive_read_close(a);
    archive_read_free(a);
    archive_write_close(ext);
    archive_write_free(ext);

    if (success) {
        printf("==> Extraction complete.\n");
    } else {
        fprintf(stderr, "Error: Extraction failed.\n");
    }

    return success;
}
