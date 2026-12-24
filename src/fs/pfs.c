#include <fs/pfs.h>
#include <fs/fsresolver.h>
#include <error/error.h>
#include <drivers/vga/vga.h>
#include <array.h>
#define INFINITE_LOOP_PROTECTION 10000000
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
    result->content = kmalloc(result->content_size);
    for (int j = 0; j < result->content_size; j++) {
        result->content[j] = metadata[j];
    }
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

void freePFSNode(struct PFSNode* node) {
    if (node->parent == NULL) {
        return;
    }
    if (node->extension == true) {
        kfree(node->extension_child);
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
    struct PFSNode* node = resolvePFSPath(path, pfs->root, pfs->current, pfs->disk, &err);
    loadPFSExtension(node, pfs->disk);
    if (err) {
        RAISE(FSERR, ERR_RESOLVE, false, "Could not resolve path!");
        return;
    }
    if (node == NULL) {
        RAISE(FSERR, ERR_COULD_NOT_OPEN, false, "Couldn't open file");
        return;
    }
    struct PFSExtension* last = node->extension_child;
    while (last->sibling) {
        print(last->content);
        last = last->sibling;
    }
}


void pfs_write(const char* path, const char* content, bool overwrite, struct PFS* pfs)
{
    if (path == NULL || content == NULL || pfs == NULL ||
        pfs->root == NULL || pfs->current == NULL)
    {
        RAISE(GENERICERR, ERR_INVALID_ARGS, false, "");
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

    // Load the existing extension chain.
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

    if (content_len > sizeof(uint32_t) - old_size)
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
        // Overwriting with an empty file.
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

    // Check available disk space.
    if (pfs->lba > pfs->superblock->total_sectors ||
        extension_count > pfs->superblock->total_sectors - pfs->lba)
    {
        RAISE(GENERICERR, ERR_OUT_OF_MEMORY, false,
              "Not enough disk space");
        return;
    }

    // Build the new extension chain in RAM first.
    struct PFSExtension* first = NULL;
    struct PFSExtension* last = NULL;

    uint32_t original_lba = pfs->lba;
    uint32_t offset = 0;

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

    // Write the new extensions to disk.
    struct PFSExtension* ext = first;

    while (ext != NULL)
    {
        uint8_t* raw = encodePFSExtension(ext);

        if (raw == NULL)
        {
            // Disk writes have not been completed atomically.
            RAISE(GENERICERR, ERR_OUT_OF_MEMORY, false, "");
            goto allocation_failed;
        }

        write28(ext->sector, raw);
        kfree(raw);

        ext = ext->sibling;
    }

    // Connect the new chain to the existing chain when appending.
    if (!overwrite && old_last != NULL)
    {
        old_last->sibling = first;
        old_last->sibling_sector = first->sector;

        uint8_t* raw = encodePFSExtension(old_last);

        if (raw == NULL)
        {
            RAISE(GENERICERR, ERR_OUT_OF_MEMORY, false, "");
            goto allocation_failed;
        }

        write28(old_last->sector, raw);
        kfree(raw);
    }

    if (overwrite)
    {
        // Release the old chain from RAM.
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
    // Release the newly allocated RAM chain.
    ext = first;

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
        print("/");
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