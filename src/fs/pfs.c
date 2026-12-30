#include <fs/pfs.h>
#include <fs/fsresolver.h>
#include <error/error.h>
#include <drivers/vga/vga.h>
#include <array.h>
#define INFINITE_LOOP_PROTECTION 10000000
#define UINT32_MAX 0xFFFFFFFF
#define WRITE_U32_LE(buf, idx, val) do { \
    (buf)[(idx) + 0] = (uint8_t)((uint32_t)(val) & 0xFF); \
    (buf)[(idx) + 1] = (uint8_t)(((uint32_t)(val) >> 8) & 0xFF); \
    (buf)[(idx) + 2] = (uint8_t)(((uint32_t)(val) >> 16) & 0xFF); \
    (buf)[(idx) + 3] = (uint8_t)(((uint32_t)(val) >> 24) & 0xFF); \
} while(0)

#define READ_U32_LE(buf, idx) ( \
    ((uint32_t)(buf)[(idx) + 0])       | \
    ((uint32_t)(buf)[(idx) + 1] << 8)  | \
    ((uint32_t)(buf)[(idx) + 2] << 16) | \
    ((uint32_t)(buf)[(idx) + 3] << 24)   \
)
struct PFSNode* createPFSNode(Types type, const char* name, bool extension, struct PFSNode* parent, Mode mode, uint32_t lba, struct ATA* disk) {
    struct PFSNode* result = (struct PFSNode*)kmalloc(sizeof(struct PFSNode));
    if (result == NULL) {
        return NULL;
    }

    memset(result, 0, sizeof(struct PFSNode));
    if (parent == NULL) {
        result->parent = NULL;
        result->parent_sector = 0;
        result->sibling_sector = 0;
    }
    result->has_children = false;
    result->type = type;
    strcpy(result->name, name);
    result->name_size = strlen(name) + 1;
    result->file_size = 0;
    result->sector = lba;
    result->extension = extension;
    result->child_sector = 0;
    result->children_loaded = false;
    result->mode = mode;
    return result;
}

struct PFSExtension* createPFSExtension(Types type, struct PFSNode* parent, uint32_t lba, uint32_t start_at) {
    if (parent == NULL) {
        return NULL;
    }
    struct PFSExtension* result = kmalloc(sizeof(struct PFSExtension));
    if (result == NULL) {
        return NULL;
    }

    memset(result, 0, sizeof(struct PFSExtension));

    result->node_type = EXTENSION;
    result->parent = parent;
    result->parent_sector = parent->sector;
    result->start_at = start_at;
    result->sibling_sector = 0;
    result->sibling = NULL;
    result->content = NULL;
    result->content_size = 0;
    return result;
}

uint8_t* encodePFSNode(struct PFSNode* node) {
    uint8_t* result = (uint8_t*)kmalloc(SECTOR_SIZE);
    if (result == NULL) return NULL;
    memset(result, 0, SECTOR_SIZE);
    size_t length = node->name_size;
    int i = 0;
    result[i] = (node->node_type) << 4;
    result[i] |= (node->type & 1) << 3;
    result[i] |= (node->mode & 1) << 2;
    result[i] |= (node->extension & 1) << 1;
    result[i] |= (node->has_children & 1);
    i = 1;
    int j = 0;
    for (; j < length && i < MAX_NAMESIZE + 1; i++) {
        result[i] = (uint8_t)node->name[j];
        j++;
    }
    i = MAX_NAMESIZE + 1;
    
    WRITE_U32_LE(result, i, node->name_size);
    i += 4;
    WRITE_U32_LE(result, i, node->file_size);
    i += 4;
    WRITE_U32_LE(result, i, node->sector);
    i += 4;
    WRITE_U32_LE(result, i, node->child_sector);
    i += 4;
    WRITE_U32_LE(result, i, node->parent_sector);
    i += 4;
    WRITE_U32_LE(result, i, node->sibling_sector);
    i += 4;
    WRITE_U32_LE(result, i, node->extension_sector);
    return result;
}

uint8_t* encodePFSExtension(struct PFSExtension* extension) {
    uint8_t* result = (uint8_t*)kmalloc(SECTOR_SIZE);
    if (result == NULL) return NULL;
    memset(result, 0, SECTOR_SIZE);
    int i = 0;
    result[i] = (extension->node_type) << 4;
    i++;
    WRITE_U32_LE(result, i, extension->parent_sector);
    i += 4;
    WRITE_U32_LE(result, i, extension->sibling_sector);
    i += 4;
    WRITE_U32_LE(result, i, extension->sector);
    i += 4;
    WRITE_U32_LE(result, i, extension->content_size);
    i += 4;
    for (size_t j = 0; j < extension->content_size; j++) {
        result[i] = (uint8_t)extension->content[j];
        i++;
    }
    return result;
}

struct PFSNode* decodePFSNode(const uint8_t* metadata) {
    struct PFSNode* result = kmalloc(sizeof(struct PFSNode));
    if (result == NULL) return NULL;
    memset(result, 0, sizeof(struct PFSNode));
    int i = 0;
    result->type = (PFSNodeType)((metadata[i] >> 4) & 1);
    if (result->type == EXTENSION) return NULL;
    result->type = (Types)((metadata[i] >> 3) & 1);
    result->mode = (Mode)((metadata[i] >> 2) & 1);
    result->extension = (bool)((metadata[i] >> 1) & 1);
    result->has_children = (bool)(metadata[i] & 1);
    i++;
    i += MAX_NAMESIZE;
    result->name_size = READ_U32_LE(metadata, i);
    i += 4;
    result->file_size = READ_U32_LE(metadata, i);
    i += 4;
    result->sector = READ_U32_LE(metadata, i);
    i += 4;
    result->child_sector = READ_U32_LE(metadata, i);
    i += 4;
    result->parent_sector = READ_U32_LE(metadata, i);
    i += 4;
    result->sibling_sector = READ_U32_LE(metadata, i);
    i += 4;
    result->extension_sector = READ_U32_LE(metadata, i);
    i = 1;

    uint32_t max_chars = (result->name_size > 0) ? (result->name_size - 1): 0;
    if (max_chars >= MAX_NAMESIZE) {
        max_chars = MAX_NAMESIZE - 1;
    }

    for (int j = 0; j < max_chars; j++) {
        result->name[j] = metadata[i];
        i++;
    }

    result->name[max_chars] = '\0';
    result->child = NULL;
    result->parent = NULL;
    result->nextSibling = NULL;
    result->children_loaded = false;
    result->extension_child = NULL;
    result->extension_loaded = false;
    return result;
}

struct PFSExtension* decodePFSExtension(const uint8_t* metadata) {
    struct PFSExtension* result = kmalloc(sizeof(struct PFSExtension));
    if (result == NULL) return NULL;
    memset(result, 0, sizeof(struct PFSExtension));
    int i = 0;
    result->node_type = (PFSNodeType)((metadata[i] >> 4) & 1);
    if (result->node_type == NORMAL) return NULL;
    i++;
    result->parent_sector = READ_U32_LE(metadata, i);
    i += 4;
    result->sibling_sector = READ_U32_LE(metadata, i);
    i += 4;
    result->sector = READ_U32_LE(metadata, i);
    i += 4;
    result->content_size = READ_U32_LE(metadata, i);
    i += 4;
    result->content = kmalloc(result->content_size + 1);
    for (int j = 0; j < result->content_size; j++) {
        result->content[j] = metadata[j + i];
    }
    result->content[result->content_size] = '\0';
    result->parent = NULL;
    result->sibling = NULL;
    return result;
}

struct PFSSector* decodePFSSector(const uint8_t* metadata) {
    struct PFSSector* result = kmalloc(sizeof(struct PFSSector));
    if (result == NULL) return NULL;
    memset(result, 0, sizeof(struct PFSSector));
    int i = 0;
    result->nodetype = (PFSNodeType)((metadata[i] >> 4) & 1);
    switch (result->nodetype) {
        case NORMAL:
            result->get.node = decodePFSNode(metadata);
            break;
        case EXTENSION:
            result->get.ext = decodePFSExtension(metadata);
            break;
    }
    return result;
}



struct PFSNode* findPFSNode(const char* name, struct PFSNode* dir, struct ATA* disk, bool recursive) {
    if (dir == NULL)
        return NULL;
    
    
    loadPFSNode(dir, disk);

    if (dir->child == NULL) {return NULL;}
    struct PFSNode *node = dir->child;
    struct PFSNode *foundit;
    while (node)
    {
        if (node->type == Folder && recursive)
        {
            foundit = findPFSNode(name, node, disk, true);
            if (foundit != NULL)
            {
                return foundit;
            }
        }
        if (streq(node->name, name))
        {
            return node;
        }
        node = node->nextSibling;
    }

    return NULL;
}

void loadPFSNode(struct PFSNode* parent, struct ATA* disk) {
    if (parent == NULL) {return;}
    if (parent->children_loaded) {return;}
    if (!parent->has_children) {return;} 
    if (parent->child_sector == 0) {return;}
    uint32_t lba = parent->child_sector;
    uint8_t* raw = kmalloc(SECTOR_SIZE);
    if (raw == NULL) return;
    read28(lba, raw);
    struct PFSNode* child = decodePFSNode(raw);
    if (child == NULL) {
        parent->children_loaded = false;
        kfree(raw);
        return;
    }
    parent->child = child;
    child->parent = parent;
    while (child->sibling_sector != 0) {
        if (lba > 0x0FFFFFFF) break;
        lba = child->sibling_sector;
        read28(lba, raw);
        child->nextSibling = decodePFSNode(raw);
        if (child->nextSibling == NULL) break;
        child->nextSibling->parent = child->parent;
        child = child->nextSibling;
    }
    parent->children_loaded = true;
    kfree(raw);
}


void pfsDestroyExtensions(struct PFSNode* node, bool remove_from_disk, struct PFS* pfs)
{
    if (node == NULL)
        return;

    struct PFSExtension* ext = node->extension_child;

    while (ext != NULL)
    {
        struct PFSExtension* next = ext->sibling;

        // Recursively destroy the rest of the chain.
        ext->sibling = NULL;

        if (ext->content != NULL)
            kfree(ext->content);

        if (remove_from_disk && pfs != NULL && pfs->disk != NULL)
        {
            uint8_t* empty_sector = kmalloc(SECTOR_SIZE);

            if (empty_sector != NULL)
            {
                memset(empty_sector, 0, SECTOR_SIZE);
                write28(ext->sector, empty_sector);
                kfree(empty_sector);
            }
        }

        kfree(ext);
        ext = next;
    }

    node->extension_child = NULL;
    node->extension_sector = 0;
    node->extension = false;
    node->extension_loaded = true;
    node->file_size = 0;

    if (remove_from_disk && pfs != NULL)
        writePFSNode(node, node->sector, pfs->disk);
}


void loadPFSExtension(struct PFSNode* parent, struct ATA* disk) { // TODO: add a limit for lazy-loading
    if (parent == NULL) {return;}
    if (!parent->extension) return;
    if (parent->extension_sector == 0) return;
    uint32_t lba = parent->extension_sector;
    uint8_t* raw = kmalloc(SECTOR_SIZE);
    if (raw == NULL) return;
    read28(lba, raw);
    struct PFSExtension* ext = decodePFSExtension(raw);
    if (ext == NULL) {
        parent->extension_loaded = false;
        kfree(raw);
        return;
    }
    parent->extension_child = ext;
    ext->parent = parent;
    while (ext->sibling_sector != 0) {
        if (lba > 0x0FFFFFFF) break;
        lba = ext->sibling_sector;
        read28(lba, raw);
        ext->sibling = decodePFSExtension(raw);
        if (ext->sibling == NULL) break;
        ext->sibling->parent = ext->parent;
        ext = ext->sibling;
    }

    parent->extension_loaded = true;
    kfree(raw);
}

void freePFSNode(struct PFSNode* node, struct PFS* pfs) {
    if (node->parent == NULL) {
        return;
    }
    if (node->extension == true) {
        pfsDestroyExtensions(node, false, pfs);
    }
    struct PFSNode* parent = node->parent;
    if (parent->child == node) {
        parent->child = node->nextSibling;
        kfree(node);
        return;
    }
    struct PFSNode* prev = parent->child;
    while (prev && prev->nextSibling != node) {
        prev = prev->nextSibling;
    }

    if (prev)
        prev->nextSibling = node->nextSibling;
    
    kfree(node);
}


void removePFSNode(struct PFSNode* node, struct PFS* pfs) {
    if (node == NULL || pfs == NULL || pfs->disk == NULL)
        return;

    if (node->parent == NULL)
        return; // Cannot remove root.

    struct PFSNode* parent = node->parent;

    loadPFSNode(parent, pfs->disk);

    // Recursively destroy directory contents.
    if (node->type == Folder) {
        loadPFSNode(node, pfs->disk);

        while (node->child != NULL) {
            removePFSNode(node->child, pfs);

            // Stop if deletion failed.
            if (node->child != NULL &&
                node->child->parent == node) {
                return;
            }
        }
    }

    // Destroy file extensions.
    if (node->extension) {
        if (!node->extension_loaded)
            loadPFSExtension(node, pfs->disk);

        if (!node->extension_loaded) {
            RAISE(FSERR, ERR_COULD_NOT_OPEN, false,
                  "Could not load extensions");
            return;
        }

        pfsDestroyExtensions(node, true, pfs);
    }

    struct PFSNode* prev = NULL;

    if (parent->child == node) {
        parent->child = node->nextSibling;
        parent->child_sector = node->sibling_sector;

        if (parent->child == NULL)
            parent->has_children = false;

        writePFSNode(parent, parent->sector, pfs->disk);
    }
    else {
        prev = parent->child;

        while (prev != NULL && prev->nextSibling != node)
            prev = prev->nextSibling;

        if (prev == NULL)
            return;

        prev->nextSibling = node->nextSibling;
        prev->sibling_sector = node->sibling_sector;

        writePFSNode(prev, prev->sector, pfs->disk);
    }

    // Clear the deleted node's sector.
    uint8_t* empty = kmalloc(SECTOR_SIZE);

    if (empty != NULL) {
        memset(empty, 0, SECTOR_SIZE);
        write28(node->sector, empty);
        kfree(empty);
    }

    kfree(node);
}

void removePFSNodeRecursively(struct PFSNode* node, struct PFS* pfs) {
    if (!node || !pfs || !pfs->disk || !node->parent)
        return;

    // Load and recursively remove children
    if (node->type == Folder) {
        loadPFSNode(node, pfs->disk);

        while (node->child) {
            removePFSNode(node->child, pfs);
        }
    }

    // Remove extensions
    if (node->extension) {
        if (!node->extension_loaded)
            loadPFSExtension(node, pfs->disk);

        pfsDestroyExtensions(node, true, pfs);
    }

    struct PFSNode* parent = node->parent;

    // Unlink from parent's child list
    if (parent->child == node) {
        parent->child = node->nextSibling;
        parent->child_sector = node->sibling_sector;

        if (!parent->child) {
            parent->has_children = false;
            parent->child_sector = 0;
        }

        writePFSNode(parent, parent->sector, pfs->disk);
    } else {
        struct PFSNode* prev = parent->child;

        while (prev && prev->nextSibling != node)
            prev = prev->nextSibling;

        if (prev) {
            prev->nextSibling = node->nextSibling;
            prev->sibling_sector = node->sibling_sector;
            writePFSNode(prev, prev->sector, pfs->disk);
        }
    }

    // Clear the node's disk sector
    uint8_t empty[SECTOR_SIZE] = {0};
    write28(node->sector, empty);

    kfree(node);
}

void freePFSExtension(struct PFSExtension* extension) {
    if (extension->parent == NULL) {
        return;
    }
    
    struct PFSNode* parent = extension->parent;
    if (parent->extension_child == extension) {
        parent->extension_child = extension->sibling;
        kfree(extension);
        return;
    }
    struct PFSExtension* prev = parent->extension_child;
    while (prev && prev->sibling != extension) {
        prev = prev->sibling;
    }

    if (prev)
        prev->sibling = extension->sibling;
    
    kfree(extension);
}

void unlinkPFSChild(struct PFSNode* node, struct PFS* pfs) {
    if (!node || !node->parent || !pfs || !pfs->disk)
        return;

    struct PFSNode* parent = node->parent;
    loadPFSNode(parent, pfs->disk);

    if (parent->child == node) {
        parent->child = node->nextSibling;
        parent->child_sector = node->sibling_sector;
    }
    else {
        struct PFSNode* prev = parent->child;

        while (prev && prev->nextSibling != node)
            prev = prev->nextSibling;

        if (!prev)
            return;

        prev->nextSibling = node->nextSibling;
        prev->sibling_sector = node->sibling_sector;

        writePFSNode(prev, prev->sector, pfs->disk);
    }

    if (!parent->child) {
        parent->has_children = false;
        parent->child_sector = 0;
    }

    writePFSNode(parent, parent->sector, pfs->disk);

    node->parent = NULL;
    node->nextSibling = NULL;
}

bool appendPFSChild(struct PFSNode* parent, struct PFSNode* child, struct ATA* disk) {
    if (parent == NULL || child == NULL)
        return false;
    
    loadPFSNode(parent, disk);

    child->parent = parent;
    child->parent_sector = parent->sector;
    child->nextSibling = NULL;
    child->sibling_sector = 0;
    if (parent->child == NULL)
    {
        parent->has_children = true;
        parent->children_loaded = true;
        parent->child = child;
        parent->child_sector = child->sector;
        uint8_t* raw_parent = encodePFSNode(parent);
        uint8_t* raw_child = encodePFSNode(child);
        write28(parent->sector, raw_parent);
        write28(child->sector, raw_child);
        kfree(raw_parent);
        kfree(raw_child);
        return true;
    }
    struct PFSNode* last = parent->child;
    uint32_t previous = 0;
    while (last->nextSibling != NULL) {
        if (last->sector == 0) return false;
        last = last->nextSibling;
        if (previous >= INFINITE_LOOP_PROTECTION) return false;
        previous++;
    }

    if (last == child || last->sector == child->sector) {
        return false; // Evita que un nodo se apunte a sí mismo
    }
    last->sibling_sector = child->sector; 
    last->nextSibling = child;
    uint8_t* raw_last = encodePFSNode(last);
    uint8_t* raw_child = encodePFSNode(child);
    write28(last->sector, raw_last);
    write28(child->sector, raw_child);
    kfree(raw_last);
    kfree(raw_child);
    return true;
}

void writePFSNode(struct PFSNode* node, uint32_t sector, struct ATA* disk) {
    if (node == NULL) return;
    node->sector = sector;
    uint8_t* raw = encodePFSNode(node);
    
    if (raw == NULL) return;

    write28(sector, raw);
    kfree(raw);
}


struct PFSSuperblock* createSuperBlock(uint32_t root_lba, uint32_t total_sectors) {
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

uint8_t* encodeSuperblock(struct PFSSuperblock* block) {
    uint8_t* result = (uint8_t*)kmalloc(SECTOR_SIZE);
    memset(result, 0, SECTOR_SIZE);
    int i = 0;
    WRITE_U32_LE(result, i, block->magic);
    i += 4;
    WRITE_U32_LE(result, i, block->version);
    i += 4;
    WRITE_U32_LE(result, i, block->root_lba);
    i += 4;
    WRITE_U32_LE(result, i, block->total_sectors);
    i += 4;
    WRITE_U32_LE(result, i, block->total_written_sectors);
    return result;
}

struct PFSSuperblock* decodeSuperblock(const uint8_t* metadata) {
    struct PFSSuperblock* result = kmalloc(sizeof(struct PFSSuperblock));
    int i = 0;
    result->magic = READ_U32_LE(metadata, i);
    i += 4;
    result->version = READ_U32_LE(metadata, i);
    i += 4;
    result->root_lba = READ_U32_LE(metadata, i);
    i += 4;
    result->total_sectors = READ_U32_LE(metadata, i);
    i += 4;
    result->total_written_sectors = READ_U32_LE(metadata, i);
    return result;
}

void updateSuperblock(struct PFS* pfs) {
    pfs->superblock->total_written_sectors = pfs->lba;
    uint8_t* buffer = encodeSuperblock(pfs->superblock);
    write28(1, buffer);
    kfree(buffer);
}

void pfs_init(struct ATA* disk, struct PFS* pfs) {
    pfs->disk = disk;
    pfs->lba = 0;
    pfs->superblock = NULL;
    pfs->root = NULL;
    pfs->current = NULL;
}

void pfs_format(struct PFS* pfs) {
    print("Starting format.\n");
    print("Creating Superblock...");
    pfs->superblock = createSuperBlock(2, getTotalSectors(pfs->disk));
    print(" Done\n");
    print("Creating root...");
    pfs->lba = 2;
    pfs->root = createPFSNode(Folder, "/", false, NULL, ReadWrite, pfs->lba, pfs->disk);
    print(" Done\n");
    print("Writing root folder to disk...");
    writePFSNode(pfs->root, pfs->lba, pfs->disk);
    pfs->lba++;
    print(" Done\n");
    updateSuperblock(pfs);
    kfree(pfs->superblock);
    kfree(pfs->root);
    pfs->superblock = NULL;
    pfs->root = NULL;
    pfs->current = NULL;
    pfs->lba++;
}

void pfs_mount(struct PFS* pfs) {
    if (pfs->superblock != NULL && pfs->root != NULL && pfs->current != NULL) {
        print("Already mounted.\n");
        return;
    }
    print("Starting mount\n");
    pfs->lba = 1;
    uint8_t* buffer = (uint8_t*)kmalloc(SECTOR_SIZE);
    if (buffer == NULL) {
        return;
    }
    print("Reading superblock metadata...");
    read28(pfs->lba, buffer);
    print(" Done\n");
    print("Decoding superblock...");
    pfs->superblock = decodeSuperblock(buffer);
    print(" Done\n");
    if (pfs->superblock->magic != PFS_MAGIC) {pfs->superblock->valid = false; print("The superblock's magic isn't valid\n"); return;}
    pfs->lba++;
    print("Reading root...");
    read28(pfs->lba, buffer);
    print(" Done\n");
    print("Decoding root...");
    pfs->root = decodePFSNode(buffer);
    print(" Done\n");
    pfs->current = pfs->root;
    print("Loading root folder to RAM...");
    loadPFSNode(pfs->root, pfs->disk);
    print(" Done\n");
    print("Mounted successfully!\n");
    pfs->lba = pfs->superblock->total_written_sectors;
}

void pfs_printData(struct PFS* pfs) {
    print("Getting superblock info...\n");
    print("Magic: ");
    print(hexToString(pfs->superblock->magic));
    print("\n");
    print("All sectors: ");
    print(intToString(pfs->superblock->total_sectors));
    print("\n");
    print("Root sector: ");
    print(intToString(pfs->superblock->root_lba));
    print("\n");
    print("Getting root info...\n");
    print("Has children: ");
    print(pfs->root->has_children ? "true" : "false");
    print("\n");
    print("Children Loaded: ");
    print(pfs->root->children_loaded ? "true" : "false");
    print("\n");
    print("Current Sector: ");
    print(intToString(pfs->superblock->total_written_sectors));
    print("\n");
}


void pfs_create(const char* path, Mode mode, struct PFS* pfs)
{
    if (path == NULL || pfs == NULL || pfs->root == NULL ||
        pfs->current == NULL || pfs->disk == NULL)
    {
        RAISE(GENERICERR, ERR_INVALID_ARGS, false, "Invalid arguments");
        return;
    }

    struct PFSParentResult result = resolvePFSParent(
        path, pfs->root, pfs->current, pfs->disk
    );

    if (result.err || result.parent == NULL)
    {
        RAISE(FSERR, ERR_RESOLVE, false,
              "Could not resolve the path to the parent");
        return;
    }

    // Check for duplicates before allocating anything.
    if (findPFSNode(result.name, result.parent, pfs->disk, false) != NULL)
    {
        RAISE(FSERR, ERR_ALREADY_EXISTS, false, "Already exists");
        return;
    }

    if (pfs->lba >= pfs->superblock->total_sectors)
    {
        RAISE(GENERICERR, ERR_OUT_OF_MEMORY, false,
              "No disk space available");
        return;
    }

    struct PFSNode* newFile = createPFSNode(
        File, result.name, false, NULL, mode, pfs->lba, pfs->disk
    );

    if (newFile == NULL)
    {
        RAISE(GENERICERR, ERR_OUT_OF_MEMORY, false, "Out of memory");
        return;
    }

    if (!appendPFSChild(result.parent, newFile, pfs->disk))
    {   
        kfree(newFile);
        RAISE(FSERR, ERR_RESOLVE, false,
              "Failed to append child to parent");
        return;
    }
    pfs->lba++;
    updateSuperblock(pfs);
}



void pfs_read(const char* path, Mode m, struct PFS* pfs) {
    bool err = false;

    if (!pfs || !pfs->root || !pfs->disk) {
        RAISE(FSERR, ERR_COULD_NOT_OPEN, false, "Invalid PFS");
        return;
    }

    struct PFSNode* node = resolvePFSPath(
        path, pfs->root, pfs->current, pfs->disk, &err
    );

    if (err) {
        RAISE(FSERR, ERR_RESOLVE, false, "Could not resolve path!");
        return;
    }

    if (!node) {
        RAISE(FSERR, ERR_COULD_NOT_OPEN, false, "Couldn't open file");
        return;
    }

    if (node->type != File) {
        RAISE(FSERR, ERR_COULD_NOT_OPEN, false, "Not a file");
        return;
    }

    if (!node->extension)
        return;

    loadPFSExtension(node, pfs->disk);

    struct PFSExtension* last = node->extension_child;

    while (last) {
        if (last->content)
            print(last->content);

        last = last->sibling;
    }
    print("\n");
}





void pfs_write(const char* path, const char* content, bool overwrite, struct PFS* pfs)
{
    if (path == NULL || content == NULL || pfs == NULL ||
        pfs->root == NULL || pfs->current == NULL ||
        pfs->disk == NULL || pfs->superblock == NULL)
    {
        RAISE(GENERICERR, ERR_INVALID_ARGS, false, "Invalid arguments");
        return;
    }

    bool err = false;
    struct PFSNode* file = resolvePFSPath(
        path, pfs->root, pfs->current, pfs->disk, &err
    );

    if (err || file == NULL)
    {
        RAISE(FSERR, ERR_RESOLVE, false, "Could not resolve file");
        return;
    }

    if (file->type != File)
    {
        RAISE(FSERR, ERR_INVALID_ARGS, false, "Cannot write to a directory");
        return;
    }

    size_t content_len = strlen(content);

    if (content_len == 0 && !overwrite)
        return;

    if (file->extension)
    {
        loadPFSExtension(file, pfs->disk);

        if (!file->extension_loaded)
        {
            RAISE(FSERR, ERR_COULD_NOT_OPEN, false,
                  "Could not load file extensions");
            return;
        }
    }

    struct PFSExtension* old_last = NULL;

    if (!overwrite && file->extension_child != NULL)
    {
        old_last = file->extension_child;

        while (old_last->sibling != NULL)
            old_last = old_last->sibling;
    }

    uint32_t old_size = overwrite ? 0 : file->file_size;

    if (content_len > UINT32_MAX - old_size)
    {
        RAISE(GENERICERR, ERR_INVALID_ARGS, false, "File too large");
        return;
    }

    uint32_t new_size = old_size + (uint32_t)content_len;

    uint32_t extension_count =
        (uint32_t)(content_len / 491) +
        (content_len % 491 != 0);

    if (extension_count == 0)
    {
        struct PFSExtension* ext = file->extension_child;

        while (ext != NULL)
        {
            struct PFSExtension* next = ext->sibling;

            if (ext->content != NULL)
                kfree(ext->content);

            kfree(ext);
            ext = next;
        }

        file->extension_child = NULL;
        file->extension_sector = 0;
        file->extension = false;
        file->extension_loaded = true;
        file->file_size = 0;

        writePFSNode(file, file->sector, pfs->disk);
        return;
    }

    if (pfs->lba > pfs->superblock->total_sectors ||
        extension_count > pfs->superblock->total_sectors - pfs->lba)
    {
        RAISE(GENERICERR, ERR_OUT_OF_MEMORY, false,
              "Not enough disk space");
        return;
    }

    struct PFSExtension* first = NULL;
    struct PFSExtension* last = NULL;

    uint32_t original_lba = pfs->lba;
    uint32_t offset = 0;

    // Build the extension chain in RAM.
    for (uint32_t i = 0; i < extension_count; i++)
    {
        uint32_t chunk_size = content_len - offset;

        if (chunk_size > 491)
            chunk_size = 491;

        struct PFSExtension* ext = createPFSExtension(
            EXTENSION, file, pfs->lba, old_size + offset
        );

        if (ext == NULL)
            goto allocation_failed;

        ext->sector = pfs->lba;
        ext->content = kmalloc(chunk_size + 1);

        if (ext->content == NULL)
        {
            kfree(ext);
            goto allocation_failed;
        }

        memcpy(ext->content, content + offset, chunk_size);
        ext->content[chunk_size] = '\0';
        ext->content_size = chunk_size;

        if (last != NULL)
        {
            last->sibling = ext;
            last->sibling_sector = ext->sector;
        }
        else
        {
            first = ext;
        }

        last = ext;
        pfs->lba++;
        offset += chunk_size;
    }

    // Encode every extension before writing anything.
    uint8_t** encoded = kmalloc(extension_count * sizeof(uint8_t*));

    if (encoded == NULL)
        goto allocation_failed;

    struct PFSExtension* ext = first;

    for (uint32_t i = 0; i < extension_count; i++)
    {
        encoded[i] = encodePFSExtension(ext);

        if (encoded[i] == NULL)
        {
            for (uint32_t j = 0; j < i; j++)
                kfree(encoded[j]);

            kfree(encoded);
            goto allocation_failed;
        }

        ext = ext->sibling;
    }

    // Prepare the updated old extension without changing its RAM links yet.
    uint8_t* old_last_raw = NULL;

    if (!overwrite && old_last != NULL)
    {
        struct PFSExtension* saved_sibling = old_last->sibling;
        uint32_t saved_sector = old_last->sibling_sector;

        old_last->sibling = first;
        old_last->sibling_sector = first->sector;

        old_last_raw = encodePFSExtension(old_last);

        old_last->sibling = saved_sibling;
        old_last->sibling_sector = saved_sector;

        if (old_last_raw == NULL)
        {
            for (uint32_t i = 0; i < extension_count; i++)
                kfree(encoded[i]);

            kfree(encoded);
            goto allocation_failed;
        }
    }

    // Write the new extensions.
    ext = first;

    for (uint32_t i = 0; i < extension_count; i++)
    {
        write28(ext->sector, encoded[i]);
        kfree(encoded[i]);
        ext = ext->sibling;
    }

    kfree(encoded);

    // Commit the append to the existing chain.
    if (!overwrite && old_last != NULL)
    {
        write28(old_last->sector, old_last_raw);
        kfree(old_last_raw);

        old_last->sibling = first;
        old_last->sibling_sector = first->sector;
    }

    // Replace the old chain when overwriting.
    if (overwrite)
    {
        struct PFSExtension* old = file->extension_child;

        while (old != NULL)
        {
            struct PFSExtension* next = old->sibling;

            if (old->content != NULL)
                kfree(old->content);

            kfree(old);
            old = next;
        }

        file->extension_child = first;
        file->extension_sector = first->sector;
    }
    else if (old_last == NULL)
    {
        file->extension_child = first;
        file->extension_sector = first->sector;
    }

    file->extension = true;
    file->extension_loaded = true;
    file->file_size = new_size;

    writePFSNode(file, file->sector, pfs->disk);
    updateSuperblock(pfs);

    return;

allocation_failed:
    {
        struct PFSExtension* ext = first;

        while (ext != NULL)
        {
            struct PFSExtension* next = ext->sibling;

            if (ext->content != NULL)
                kfree(ext->content);

            kfree(ext);
            ext = next;
        }

        pfs->lba = original_lba;
    }
}




void pfs_mdir(const char* path, Mode mode, struct PFS* pfs) {
    struct PFSParentResult node = resolvePFSParent(path, pfs->root, pfs->current, pfs->disk);
    if (node.err) {
        RAISE(FSERR, ERR_RESOLVE, false, "Resolve failed");
        return;
    }
    if (node.parent == NULL) {
        RAISE(MEMERR, ERR_NULLPTR, false, "The parent of the specified file does not exist");
        return;
    }

    if (findPFSNode(node.name, node.parent, pfs->disk, false)) {
        RAISE(FSERR, ERR_ALREADY_EXISTS, false, "The folder already exists. Name it differently");
        return;
    }

    struct PFSNode* newFolder = createPFSNode(Folder, node.name, false, node.parent, mode, pfs->lba, pfs->disk);
    if (newFolder == NULL) {
        RAISE(MEMERR, ERR_NULLPTR, false, "Couldn't create new folder");
        return;
    }

    pfs->lba++;

    appendPFSChild(node.parent, newFolder, pfs->disk);

    updateSuperblock(pfs);
}

void pfs_ls(const char* path, struct PFS* pfs) {
    bool err = false;
    struct PFSNode* result = resolvePFSPath(path, pfs->root, pfs->current, pfs->disk, &err); 
    //print(hexToString((uint32_t)result));
    if (err == true) {
        RAISE(FSERR, ERR_RESOLVE, false, "Resolve failed!");
        return;
    }
    if (result == NULL) {
        RAISE(MEMERR, ERR_NULLPTR, false, "Couldn't find any struct PFSNodes in memory!!");
        return;
    }

    loadPFSNode(result, pfs->disk);

    if (result->type == File) {
        print(result->name);
        return;
    }

    if (result->type == Folder && result->has_children == false) {
        print("(empty)\n");
        return;
    }

    struct PFSNode* last = result->child;
    while (last) {
        print(last->name);
        if (last->type == Folder) {
            print("/");
        }
        print("\n");
        last = last->nextSibling;
    }
}

void pfs_getSectorData(uint32_t sector) {
    uint8_t* data = (uint8_t*)kmalloc(SECTOR_SIZE);
    read28(sector, data);
    if (data == NULL) {
        kfree(data);
        print("Unknown Sector\n");
        return;
    }
    
    struct PFSNode* node = decodePFSNode(data);
    print("Name: ");
    print(node->name);
    print("\n");
    print("Sector: ");
    print(intToString(node->sector));
    print("\n");
    print("Has subfiles or subfolders: ");
    print(node->has_children ? "Yes" : "No");
    print("\n");
}

void pfs_cd(const char* path, struct PFS* pfs) {
    bool err = false;
    struct PFSNode* target = resolvePFSPath(path, pfs->root, pfs->current, pfs->disk, &err);
    if (err) {
        RAISE(FSERR, ERR_NOT_FOUND, false, path);
        return;
    }

    if (target == NULL) {
        RAISE(FSERR, ERR_NOT_FOUND, false, "Target is null pointer");
        return;
    }

    if (target->type != Folder) {
        RAISE(FSERR, ERR_NOT_A_FOLDER, false, "");
        return;
    }
    
    pfs->current = target;
}

void pfs_pwd(struct PFS* pfs)
{
    if (pfs->current->parent == NULL)
    {
        println("/");
        return;
    }

    struct PFSNode** dirs = NULL;
    size_t dir_size = 0;
    struct PFSNode *dir = pfs->current;
    while (dir->parent != NULL)
    {
        struct PFSNode** temp_dirs = krealloc(dirs, (dir_size + 1) * sizeof(struct PFSNode*));
        if (!temp_dirs) {
            return;
        }
        dirs = temp_dirs;
        dirs[dir_size] = dir; 
        dir = dir->parent;
        dir_size++;
    }


    reverse(dirs, dir_size, sizeof(struct PFSNode*));
    size_t count = 0;
    while (count < dir_size)
    {
        struct PFSNode *printme = dirs[count];
        print("/");
        print(printme->name);
        count++;
    }
    if (pfs->current->type == Folder) {
        print("/");
    }
    print("\n");
    kfree(dirs);
}


void pfs_rm(const char* path, struct PFS* pfs, bool recursive) {
    if (!path || !pfs)
        return;

    bool err = false;
    struct PFSNode* node = resolvePFSPath(path, pfs->root, pfs->current, pfs->disk, &err);
    if (err) {
        RAISE(FSERR, ERR_RESOLVE, false, NULL);
        return;
    }
    if (!node) {
        print("Target not found\n");
        return;
    }

    if (node == pfs->root) {
        print("Cannot remove root directory\n");
        return;
    }

    if (node->type == Folder && !recursive) {
        print("Cannot remove directory without recursive flag\n");
        return;
    }

    removePFSNode(node, pfs);
}

void pfs_rmdir(const char* path, struct PFS* pfs) {
    if (path == NULL) {
        print("Usage: rmdir <directory>\n");
        return;
    }

    bool err = false;
    struct PFSNode* node = resolvePFSPath(path, pfs->root, pfs->current, pfs->disk, &err);

    if (err) {
        RAISE(FSERR, ERR_RESOLVE, false, NULL);
        return;
    }
    if (!node) {
        print("Directory not found\n");
        return;
    }

    if (node->type != Folder) {
        print("Target is not a directory\n");
        return;
    }

    if (node == pfs->root) {
        print("Cannot remove root directory\n");
        return;
    }

    loadPFSNode(node, pfs->disk);

    if (node->child) {
        print("Directory is not empty\n");
        return;
    }

    removePFSNode(node, pfs);
}

void pfs_mv(const char* path, const char* newPath, struct PFS* pfs) {
    if (!path || !newPath || !pfs) {
        RAISE(GENERICERR, ERR_INVALID_ARGS, false, NULL);
        return;
    }

    bool err = false;

    struct PFSNode* node = resolvePFSPath(
        path, pfs->root, pfs->current, pfs->disk, &err
    );

    if (err || !node) {
        RAISE(FSERR, ERR_RESOLVE, false, NULL);
        return;
    }

    if (node == pfs->root) {
        RAISE(FSERR, ERR_INVALID_ARGS, false,
              "Cannot move root directory");
        return;
    }

    // Save the original name in case the destination is a directory.
    char original_name[MAX_NAMESIZE];
    strcpy(original_name, node->name);

    // First, check whether the destination already exists.
    err = false;

    struct PFSNode* existing = resolvePFSPath(
        newPath, pfs->root, pfs->current, pfs->disk, &err
    );

    struct PFSNode* dest_parent = NULL;
    const char* dest_name = NULL;

    if (!err && existing != NULL) {
        if (existing->type != Folder) {
            RAISE(FSERR, ERR_INVALID_ARGS, false,
                  "Destination already exists and is not a directory");
            return;
        }

        // Destination is an existing directory.
        dest_parent = existing;
        dest_name = original_name;
    }
    else {
        // Destination does not exist: interpret it as a new path.
        struct PFSParentResult dest = resolvePFSParent(
            newPath, pfs->root, pfs->current, pfs->disk
        );

        if (dest.err || !dest.parent || dest.parent->type != Folder) {
            RAISE(FSERR, ERR_RESOLVE, false, NULL);
            return;
        }

        dest_parent = dest.parent;
        dest_name = dest.name;
    }

    if (strlen(dest_name) >= MAX_NAMESIZE) {
        RAISE(FSERR, ERR_INVALID_ARGS, false, "Filename too long");
        return;
    }

    // Prevent moving a directory into itself or a descendant.
    if (node->type == Folder) {
        struct PFSNode* current = dest_parent;

        while (current) {
            if (current == node) {
                RAISE(FSERR, ERR_INVALID_ARGS, false,
                      "Cannot move a directory into itself");
                return;
            }

            current = current->parent;
        }
    }

    // Check for duplicate names in the destination.
    loadPFSNode(dest_parent, pfs->disk);

    for (struct PFSNode* child = dest_parent->child;
         child != NULL; child = child->nextSibling) {

        if (child != node && streq(child->name, dest_name)) {
            RAISE(FSERR, ERR_INVALID_ARGS, false,
                  "Destination already contains this name");
            return;
        }
    }

    // Move and rename.
    unlinkPFSChild(node, pfs);

    strcpy(node->name, dest_name);
    node->name_size = strlen(dest_name) + 1;

    node->parent = dest_parent;
    node->parent_sector = dest_parent->sector;

    if (!appendPFSChild(dest_parent, node, pfs->disk)) {
        RAISE(FSERR, ERR_RESOLVE, false,
              "Could not append moved node");
        return;
    }
}