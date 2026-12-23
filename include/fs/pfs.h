#pragma once
#include <stdint.h>
#include <drivers/ATA/ATA.h>
#include <fs/fsresolver.h>
#include <fs/fsnode.h>
#include <memory.h>
#include <stdbool.h>
#define CURRENT_PFS_VERSION 0

inline struct PFSSuperblock* createSuperBlock(uint32_t root_lba, uint32_t total_sectors) {
    struct PFSSuperblock* superblock = (struct PFSSuperblock*)kmalloc(sizeof(struct PFSSuperblock));
    if (root_lba == 1) {
        root_lba = 2;
    }
    superblock->magic = PFS_MAGIC;
    superblock->version = CURRENT_PFS_VERSION;
    superblock->root_lba = root_lba;
    superblock->total_sectors = total_sectors;
    superblock->total_written_sectors = root_lba + 1;
    return superblock;
}



struct PFS {
    struct ATA* disk;
    struct PFSSuperblock* superblock;
    struct PFSNode* root;
    struct PFSNode* current;
    uint32_t lba;
};

void pfs_init(struct ATA* disk, struct PFS* pfs);


void pfs_format();
void pfs_mount();
void pfs_create(const char* path, Mode mode);
struct PFSNode* pfs_open(const char* path, Mode mode);
void pfs_mdir(const char* path, Mode mode);
void pfs_ls(const char* path);
void pfs_cd(const char* path);
void pfs_printData();
void pfs_updateSuperblock();
void pfs_getSectorData(uint32_t sector);
void pfs_pwd();