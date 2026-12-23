
#pragma once
#include <fs/fsnode.h>
#include <fs/fsresolver.h>
#include <memory.h>
#include <string.h>
#include <stddef.h>
#include <error/error.h>
#include <drivers/vga/vga.h>
#include <array.h>
#include <stdbool.h>
struct RamFS {
    struct FSNode *root;
    struct FSNode *current;
};

void ramfs_init(struct RamFS* ramfs);
void ramfs_mkdir(const char *n, struct RamFS* ramfs);                                          
void ramfs_ls(const char *n, struct RamFS* ramfs);
void ramfs_cd(const char *n, struct RamFS* ramfs);
void ramfs_pwd(struct RamFS* ramfs);
void ramfs_create(const char *n, struct RamFS* ramfs);
void ramfs_gettype(const char *n, struct RamFS* ramfs);
void ramfs_write(const char *filename, const char *content, bool overwrite, struct RamFS* ramfs);
void ramfs_read(const char *filename, struct RamFS* ramfs);
void ramfs_size(const char *filename, struct RamFS* ramfs);
void ramfs_rm(const char *filename, bool recursive, struct RamFS* ramfs);
void ramfs_rmdir(const char *dirname, struct RamFS* ramfs);
void ramfs_recursiveDestroy(struct FSNode *folder, struct RamFS* ramfs);
void ramfs_rename(const char *name, const char *destiny, struct RamFS* ramfs);
void ramfs_copy(const char *name, const char *destiny, struct RamFS* ramfs);
void ramfs_find(const char *name, struct RamFS* ramfs);
char *ramfs_getData(struct FSNode *node);
