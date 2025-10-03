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

    int rc = sqlite3_open(db_path, &db->handle);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Cannot open database: %s\n", sqlite3_errmsg(db->handle));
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
        "  version TEXT NOT NULL,"
        "  install_date INTEGER NOT NULL"
        ");"
        "CREATE TABLE IF NOT EXISTS files ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  package_name TEXT NOT NULL,"
        "  path TEXT NOT NULL,"
        "  FOREIGN KEY(package_name) REFERENCES packages(name)"
        ");";

    char* err_msg = NULL;
    int rc = sqlite3_exec(db->handle, sql, 0, 0, &err_msg);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Failed to create schema: %s\n", err_msg);
        sqlite3_free(err_msg);
        return false;
    }
    return true;
}

bool db_save_package(Database* db, const Package* package) {
    sqlite3_exec(db->handle, "BEGIN TRANSACTION;", 0, 0, 0);

    sqlite3_stmt* stmt_pkg;
    const char* sql_pkg = "INSERT INTO packages (name, version, install_date) VALUES (?, ?, ?);";
    int rc = sqlite3_prepare_v2(db->handle, sql_pkg, -1, &stmt_pkg, 0);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Failed to prepare statement: %s\n", sqlite3_errmsg(db->handle));
        sqlite3_exec(db->handle, "ROLLBACK;", 0, 0, 0);
        return false;
    }

    sqlite3_bind_text(stmt_pkg, 1, package->name, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt_pkg, 2, package->version, -1, SQLITE_STATIC);
    sqlite3_bind_int64(stmt_pkg, 3, package->install_date);

    if (sqlite3_step(stmt_pkg) != SQLITE_DONE) {
        fprintf(stderr, "Failed to execute package insert: %s\n", sqlite3_errmsg(db->handle));
        sqlite3_finalize(stmt_pkg);
        sqlite3_exec(db->handle, "ROLLBACK;", 0, 0, 0);
        return false;
    }
    sqlite3_finalize(stmt_pkg);

    sqlite3_stmt* stmt_file;
    const char* sql_file = "INSERT INTO files (package_name, path) VALUES (?, ?);";
    rc = sqlite3_prepare_v2(db->handle, sql_file, -1, &stmt_file, 0);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Failed to prepare statement: %s\n", sqlite3_errmsg(db->handle));
        sqlite3_exec(db->handle, "ROLLBACK;", 0, 0, 0);
        return false;
    }

    for (int i = 0; i < package->file_count; ++i) {
        sqlite3_bind_text(stmt_file, 1, package->name, -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt_file, 2, package->files[i], -1, SQLITE_STATIC);
        if (sqlite3_step(stmt_file) != SQLITE_DONE) {
            fprintf(stderr, "Failed to execute file insert: %s\n", sqlite3_errmsg(db->handle));
            sqlite3_finalize(stmt_file);
            sqlite3_exec(db->handle, "ROLLBACK;", 0, 0, 0);
            return false;
        }
        sqlite3_reset(stmt_file);
    }
    sqlite3_finalize(stmt_file);

    sqlite3_exec(db->handle, "COMMIT;", 0, 0, 0);
    return true;
}

bool db_is_package_installed(Database* db, const char* package_name) {
    sqlite3_stmt* stmt;
    const char* sql = "SELECT COUNT(*) FROM packages WHERE name = ?;";
    int rc = sqlite3_prepare_v2(db->handle, sql, -1, &stmt, 0);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Failed to prepare statement: %s\n", sqlite3_errmsg(db->handle));
        return false;
    }
    
    sqlite3_bind_text(stmt, 1, package_name, -1, SQLITE_STATIC);

    int count = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        count = sqlite3_column_int(stmt, 0);
    }
    
    sqlite3_finalize(stmt);
    return count > 0;
}

Package* db_load_package(Database* db, const char* package_name) {
    // This function can be implemented later for 'remove' and 'info' commands.
    // It would be more complex, involving two separate queries to rebuild the Package struct.
    return NULL;
}
