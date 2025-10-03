#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>
#include "weave/db/database.h"

struct Database {
    sqlite3* handle;
};

Database* db_open(const char* db_path) {
    Database* db = malloc(sizeof(Database));
    if (!db) return NULL;

    if (sqlite3_open(db_path, &db->handle) != SQLITE_OK) {
        fprintf(stderr, "Error: Cannot open database: %s\n", sqlite3_errmsg(db->handle));
        sqlite3_close(db->handle);
        free(db);
        return NULL;
    }
    return db;
}

void db_close(Database* db) {
    if (db) {
        sqlite3_close(db->handle);
        free(db);
    }
}

bool db_init_schema(Database* db) {
    const char* sql =
        "CREATE TABLE IF NOT EXISTS packages ("
        "  name TEXT PRIMARY KEY NOT NULL,"
        "  version TEXT,"
        "  description TEXT,"
        "  origin INTEGER NOT NULL,"
        "  install_date INTEGER"
        ");"
        "CREATE TABLE IF NOT EXISTS files ("
        "  path TEXT PRIMARY KEY NOT NULL,"
        "  package_name TEXT NOT NULL,"
        "  FOREIGN KEY(package_name) REFERENCES packages(name) ON DELETE CASCADE"
        ");";

    char* err_msg = NULL;
    if (sqlite3_exec(db->handle, sql, 0, 0, &err_msg) != SQLITE_OK) {
        fprintf(stderr, "Error: Failed to create schema: %s\n", err_msg);
        sqlite3_free(err_msg);
        return false;
    }
    return true;
}

bool db_add_package(Database* db, const Package* package) {
    sqlite3_exec(db->handle, "BEGIN TRANSACTION;", 0, 0, 0);

    const char* pkg_sql = "INSERT OR REPLACE INTO packages (name, version, origin, install_date) VALUES (?, ?, ?, ?);";
    sqlite3_stmt* pkg_stmt;
    if (sqlite3_prepare_v2(db->handle, pkg_sql, -1, &pkg_stmt, 0) != SQLITE_OK) {
        fprintf(stderr, "Error: Failed to prepare package statement: %s\n", sqlite3_errmsg(db->handle));
        sqlite3_exec(db->handle, "ROLLBACK;", 0, 0, 0);
        return false;
    }

    sqlite3_bind_text(pkg_stmt, 1, package->name, -1, SQLITE_STATIC);
    sqlite3_bind_text(pkg_stmt, 2, package->version, -1, SQLITE_STATIC);
    sqlite3_bind_int(pkg_stmt, 3, package->origin);
    sqlite3_bind_int64(pkg_stmt, 4, package->install_date);

    bool success = true;
    if (sqlite3_step(pkg_stmt) != SQLITE_DONE) {
        fprintf(stderr, "Error: Failed to execute package insert: %s\n", sqlite3_errmsg(db->handle));
        success = false;
    }
    sqlite3_finalize(pkg_stmt);

    if (success && package->file_count > 0) {
        const char* file_sql = "INSERT OR IGNORE INTO files (path, package_name) VALUES (?, ?);";
        sqlite3_stmt* file_stmt;
        if (sqlite3_prepare_v2(db->handle, file_sql, -1, &file_stmt, 0) != SQLITE_OK) {
            fprintf(stderr, "Error: Failed to prepare file statement: %s\n", sqlite3_errmsg(db->handle));
            success = false;
        } else {
            for (int i = 0; i < package->file_count; ++i) {
                sqlite3_bind_text(file_stmt, 1, package->files[i], -1, SQLITE_STATIC);
                sqlite3_bind_text(file_stmt, 2, package->name, -1, SQLITE_STATIC);
                if (sqlite3_step(file_stmt) != SQLITE_DONE) {
                    fprintf(stderr, "Error: Failed to execute file insert: %s\n", sqlite3_errmsg(db->handle));
                    success = false;
                    break;
                }
                sqlite3_reset(file_stmt);
            }
            sqlite3_finalize(file_stmt);
        }
    }

    if (success) {
        sqlite3_exec(db->handle, "COMMIT;", 0, 0, 0);
    } else {
        sqlite3_exec(db->handle, "ROLLBACK;", 0, 0, 0);
    }
    
    return success;
}

bool db_remove_package(Database* db, const char* package_name) {
    const char* sql = "DELETE FROM packages WHERE name = ?;";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db->handle, sql, -1, &stmt, 0) != SQLITE_OK) {
        fprintf(stderr, "Error: Failed to prepare delete statement: %s\n", sqlite3_errmsg(db->handle));
        return false;
    }

    sqlite3_bind_text(stmt, 1, package_name, -1, SQLITE_STATIC);
    
    bool success = true;
    if (sqlite3_step(stmt) != SQLITE_DONE) {
        fprintf(stderr, "Error: Failed to delete package: %s\n", sqlite3_errmsg(db->handle));
        success = false;
    }

    sqlite3_finalize(stmt);
    return success;
}

Package* db_get_package_by_name(Database* db, const char* package_name) {
    // Implementation for later
    (void)db;
    (void)package_name;
    return NULL;
}

Package** db_get_all_packages(Database* db, int* count) {
    // Implementation for later
    (void)db;
    *count = 0;
    return NULL;
}

char* db_find_owner(Database* db, const char* file_path) {
    const char* sql = "SELECT package_name FROM files WHERE path = ?;";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db->handle, sql, -1, &stmt, 0) != SQLITE_OK) {
        fprintf(stderr, "Error: Failed to prepare owner statement: %s\n", sqlite3_errmsg(db->handle));
        return NULL;
    }

    sqlite3_bind_text(stmt, 1, file_path, -1, SQLITE_STATIC);

    char* owner = NULL;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        const unsigned char* text = sqlite3_column_text(stmt, 0);
        if (text) {
            owner = strdup((const char*)text);
        }
    }

    sqlite3_finalize(stmt);
    return owner;
}
