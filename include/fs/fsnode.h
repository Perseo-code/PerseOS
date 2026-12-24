#pragma once
#include <stdint.h>
#include <stddef.h>
#include <drivers/ATA/ATA.h>

#define NAMESIZE 32
#define MAX_FILE_SIZE 4096 // 4 KiB

typedef enum PFSNodeType : bool {
    NORMAL,
    EXTENSION
} PFSNodeType;

typedef enum Types : bool {
    File,
    Folder
} Types;

struct FSNode {
    char name[NAMESIZE];
    Types type;
    struct FSNode* firstChild;
    struct FSNode* parent;
    struct FSNode* nextSibling;
    char* data;
    uint32_t size;
};

typedef enum Mode : bool {
    ReadOnly,
    ReadWrite
} Mode;

#define MAX_NAMESIZE 255
#define PFS_MAGIC 0xBADB01FF
struct PFSSuperblock {
    uint32_t magic;
    uint32_t version;

    uint32_t root_lba;
    uint32_t total_sectors;
    uint32_t total_written_sectors;
    bool valid;
};

struct PFSExtension;

struct PFSNode {
    char name[MAX_NAMESIZE];
    uint32_t name_size;
    uint32_t file_size;
    uint32_t sector;
    PFSNodeType node_type;
    Types type;
    bool extension;
    bool extension_loaded;
    bool children_loaded;
    bool has_children;
    struct PFSNode* parent;
    struct PFSNode* child;
    struct PFSExtension* extension_child;
    struct PFSNode* nextSibling;
    Mode mode;
    uint32_t extension_sector;
    uint32_t parent_sector;
    uint32_t child_sector;
    uint32_t sibling_sector;
};

struct PFSExtension { 
    PFSNodeType node_type;
    struct PFSNode* parent;
    uint32_t parent_sector;
    uint32_t sibling_sector;
    uint32_t sector;
    uint32_t start_at;
    struct PFSExtension* sibling;
    size_t content_size;
    char* content;
};

struct PFSSector {
    PFSNodeType nodetype;
    union {
        struct PFSNode* node;
        struct PFSExtension* ext;
    } get;
};

struct FSNode *createNode(const char *n, Types t, struct FSNode *p, uint32_t s, char *d, struct FSNode *f, struct FSNode *ns);
void destroyNode(struct FSNode *node);
struct FSNode *findNode(const char *name, struct FSNode* current, struct FSNode *dir, bool recursive);
struct FSNode *cloneNode(struct FSNode *node, struct FSNode *parent);
bool appendChild(struct FSNode* parent, struct FSNode* child);
struct PFSNode* createPFSNode(Types type, const char* name, bool extension, struct PFSNode* parent, Mode mode, uint32_t lba, struct ATA* disk);
uint8_t* encodePFSNode(struct PFSNode* node);
struct PFSNode* decodePFSNode(const uint8_t* metadata);
struct PFSNode* findPFSNode(const char* n, struct PFSNode* dir, struct ATA* disk, bool recursive);
void loadPFSNode(struct PFSNode* parent, struct ATA* disk); 
bool appendPFSChild(struct PFSNode* parent, struct PFSNode* child, struct ATA* disk);
void writePFSNode(struct PFSNode* node, uint32_t sector, struct ATA* disk);