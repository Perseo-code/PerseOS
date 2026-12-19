/*#pragma once
#include <string.h>
#include <fs/fsnode.h>
#include <memory.h>
#include <drivers/ATA/ATA.h>
struct ParentResult {
    struct FSNode* parent;
    char name[NAMESIZE];
};

// Ram filesystem
struct FSNode* resolvePath(const char *path, struct FSNode* root, struct FSNode* current);
struct ParentResult resolveParent(const char* path, struct FSNode* root, struct FSNode* current, bool *err);

// Hard disk's filesystem
struct PFSParentResult { 
    char name[MAX_NAMESIZE];
    struct PFSNode* parent;
    uint32_t id;
    bool err;
};

struct PFSNode* resolvePFSPath(const char* path, struct PFSNode* root, struct PFSNode* current, struct ATA* disk, bool *err);
struct PFSParentResult resolvePFSParent(const char* path, struct PFSNode* root, struct PFSNode* current, struct ATA* disk);*/