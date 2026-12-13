#pragma once
#include <string.h>
#include <fs/fsnode.h>
#include <memory.h>
#include <drivers/ATA/ATA.h>
struct ParentResult {
    FSNode* parent;
    char name[NAMESIZE];
};

// Ram filesystem
FSNode* resolvePath(const char *path, FSNode* root, FSNode* current);
ParentResult resolveParent(const char* path, FSNode* root, FSNode* current, bool &err);

// Hard disk's filesystem
struct PFSParentResult { 
    char name[MAX_NAMESIZE];
    PFSNode* parent;
    uint32_t id;
    bool err;
};

PFSNode* resolvePFSPath(const char* path, PFSNode* root, PFSNode* current, ATA* disk, bool *err);
PFSParentResult resolvePFSParent(const char* path, PFSNode* root, PFSNode* current, ATA* disk);