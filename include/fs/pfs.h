/*#pragma once
#include <stdint.h>
#include <drivers/ATA/ATA.h>
#include <fs/fsresolver.h>
#include <fs/fsnode.h>
#include <memory.h>
#include <stdbool.h>
#define CURRENT_PFS_VERSION 0
namespace FS {

inline PFSSuperblock* createSuperBlock(uint32_t root_lba, uint32_t total_sectors) {
    PFSSuperblock* superblock = (PFSSuperblock*)kmalloc(sizeof(PFSSuperblock));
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



class PFS {
private:
    struct ATA* disk;
    struct PFSSuperblock* superblock;
    struct PFSNode* root;
    struct PFSNode* current;
    uint32_t lba;
public:
    void init(struct ATA* disk) {
        this->disk = disk;
        lba = 0;
        superblock = nullptr;
        root = nullptr;
        current = nullptr;
    }

    bool disk_exists() {
        return disk->exists;
    }

    void format();
    void mount();
    void create(const char* path, Mode mode);
    struct PFSNode* open(const char* path, Mode mode);
    void mdir(const char* path, Mode mode);
    void ls(const char* path);
    void cd(const char* path);
    void printData();
    void updateSuperblock();
    void getSectorData(uint32_t sector);
    void pwd();
    struct PFSNode* getCurrent() {return current;}
};
}

inline FS::PFS persistent_filesystem;*/