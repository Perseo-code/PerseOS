#pragma once
#include <stdint.h>
#include <drivers/ATA/ATA.h>
#include <fs/fsresolver.h>
#include <fs/fsnode.h>
#include <memory.h>
#include <stdbool.h>
#define CURRENT_PFS_VERSION 0



struct PFS {
    struct ATA* disk;
    struct PFSSuperblock* superblock;
    struct PFSNode* root;
    struct PFSNode* current;
    uint32_t lba;
};

void pfs_init(struct ATA* disk, struct PFS* pfs);


void pfs_format(struct PFS* pfs);
void pfs_mount(struct PFS* pfs);
void pfs_create(const char* path, Mode mode, struct PFS* pfs);
void pfs_write(const char* path, const char* content, bool overwrite, struct PFS* pfs);
void pfs_read(const char* path, Mode mode, struct PFS* pfs);
void pfs_mdir(const char* path, Mode mode, struct PFS* pfs);
void pfs_ls(const char* path, struct PFS* pfs);
void pfs_cd(const char* path, struct PFS* pfs);
void pfs_printData(struct PFS* pfs);
void pfs_updateSuperblock(struct PFS* pfs);
void pfs_getSectorData(uint32_t sector);
void pfs_pwd(struct PFS* pfs);
void pfs_rm(const char* path, struct PFS* pfs, bool recursive);
void pfs_rmdir(const char* path, struct PFS* pfs);
void pfs_mv(const char* path, const char* newPath, struct PFS* pfs);