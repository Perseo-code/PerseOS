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

uint8_t* encodePFSNode(struct PFSNode* node) {
    print("A");
    uint8_t* result = (uint8_t*)kmalloc(SECTOR_SIZE);
    print("B");
    if (result == NULL) return NULL;
    print("C");
    memset(result, 0, SECTOR_SIZE);
    print("D");
    size_t length = node->name_size;
    int i = 0;
    for (; i < length && i < MAX_NAMESIZE; i++) {
        result[i] = (uint8_t)node->name[i];
    }
    print("E");
    i = MAX_NAMESIZE;
    result[i] = (node->type & 1) << 3;
    result[i] |= (node->mode & 1) << 2;
    result[i] |= (node->extension & 1) << 1;
    result[i] |= (node->has_children & 1);
    i++;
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
    print("F");
    return result;
}

struct PFSNode* decodePFSNode(const uint8_t* metadata) {
    struct PFSNode* result = (struct PFSNode*)kmalloc(sizeof(struct PFSNode));
    if (result == NULL) return NULL;
    memset(result, 0, sizeof(struct PFSNode));
    int i = MAX_NAMESIZE;

    result->type = (Types)((metadata[i] >> 3) & 1);
    result->mode = (Mode)((metadata[i] >> 2) & 1);
    result->extension = (bool)((metadata[i] >> 1) & 1);
    result->has_children = (bool)(metadata[i] & 1);
    i++;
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

    i = 0;

    uint32_t max_chars = (result->name_size > 0) ? (result->name_size - 1): 0;
    if (max_chars >= MAX_NAMESIZE) {
        max_chars = MAX_NAMESIZE - 1;
    }

    for (int j = 0; j < max_chars; j++) {
        result->name[j] = metadata[j];
    }

    result->name[max_chars] = '\0';
    result->child = NULL;
    result->parent = NULL;
    result->nextSibling = NULL;
    result->children_loaded = false;
    result->extension_child = NULL;
    return result;
}

struct PFSNode* findPFSNode(const char* name, struct PFSNode* dir, struct ATA* disk, bool recursive) {
    if (dir == NULL)
        return NULL;
    
    
    loadPFSNode(dir, disk);

    if (dir->child == NULL) {print("PFSFind is returning NULL\n"); return NULL;}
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

    print("PFSFind is returning NULL due to not finding the requested node\n");
    return NULL;
}

void loadPFSNode(struct PFSNode* parent, struct ATA* disk) {
    print("A\n");
    if (parent == NULL) {return;}
    print("B\n");
    if (parent->children_loaded) {return;}
    print("C\n");
    print(parent->has_children ? "HAS CHILDREN\n" : "NO CHILDREN\n");
    if (!parent->has_children) {return;} 
    print("D\n");
    if (parent->child_sector == 0) {return;}
    print("E\n");
    uint32_t lba = parent->child_sector;
    uint8_t* raw = (uint8_t*)kmalloc(SECTOR_SIZE);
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
    print("F\n");
    while (child->sibling_sector != 0) {
        if (lba > 0x0FFFFFFF) break;
        lba = child->sibling_sector;
        read28(lba, raw);
        child->nextSibling = decodePFSNode(raw);
        if (child->nextSibling == NULL) break;
        child->nextSibling->parent = child->parent;
        child = child->nextSibling;
    }
    print("G\n");
    parent->children_loaded = true;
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

bool appendPFSChild(struct PFSNode* parent, struct PFSNode* child, struct ATA* disk) {
    print("A\n");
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
        print("Parent: ");
        print(intToString(parent->sector));
        print("\n");
        print("Child sector: ");
        print(intToString(child->sector));
        print("\n");
        print(child == NULL ? "Child is NULL" : "Child isn't NULL");
        print("\n");
        print(child->name);
        print("\n");
        print(intToString(child->name_size));
        print("\n");
        print(child->type == Folder ? "Is a folder" : "Is a file");
        print("\n");
        print(child->parent == parent ? "Child es de parent" : "Child no es de parent");
        uint8_t* raw_parent = encodePFSNode(parent);
        print("Parent encoded successfully");
        uint8_t* raw_child = encodePFSNode(child);
        print("Children encoded successfully");
        write28(parent->sector, raw_parent);
        print("F\n");
        write28(child->sector, raw_child);
        print("G\n");
        kfree(raw_parent);
        kfree(raw_child);
        print("H\n");
        return true;
    }
    struct PFSNode* last = parent->child;
    uint32_t previous = 0;
    while (last->nextSibling != NULL) {
        if (last->sector == 0) return false;
        last = last->nextSibling;
        if (previous >= INFINITE_LOOP_PROTECTION) return false;
    }

    if (last == child || last->sector == child->sector) {
        return false; // Evita que un nodo se apunte a sí mismo
    }
    last->sibling_sector = child->sector; 
    last->nextSibling = child;
    uint8_t* raw_last = encodePFSNode(last);
    uint8_t* raw_child = encodePFSNode(child);
    print("E");
    print("\n");
    print(intToString(last->sector));
    print("\n");
    write28(last->sector, raw_last);
    print("F");
    print("\n");
    write28(child->sector, raw_child);
    print("G");
    print("\n");
    kfree(raw_last);
    kfree(raw_child);
    print("H\n");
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
    pfs->superblock = createSuperBlock(2, getTotalSectors());
    print(" Done\n");
    print("Creating root...");
    pfs->lba = 2;
    pfs->root = createPFSNode(Folder, "/", false, NULL, ReadWrite, pfs->lba, pfs->disk);
    print(" Done\n");
    print("Encoding superblock...");
    uint8_t* buffer = encodeSuperblock(pfs->superblock);
    print(" Done\n");
    print("Writing superblock to disk...");
    write28(1, buffer);
    print(" Done\n");
    print("Writing root folder to disk...");
    writePFSNode(pfs->root, pfs->lba, pfs->disk);
    print(" Done\n");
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

void pfs_create(const char* path, Mode mode, struct PFS* pfs) {
    struct PFSParentResult result = resolvePFSParent(path, pfs->root, pfs->current, pfs->disk);
    if (result.err == true) {
        RAISE(FSERR, ERR_RESOLVE, false, "Could not resolve the path to the parent");
        return;
    }
    if (result.parent == NULL) {
        RAISE(MEMERR, ERR_NULLPTR, false, "The path does not exist");
        return;
    }

    struct PFSNode* newFile = createPFSNode(File, result.name, false, NULL, mode, pfs->lba, pfs->disk);
    if (result.parent->child == NULL)
    {
        result.parent->child = newFile;
    }
    else
    {
        if (findPFSNode(result.name, result.parent, pfs->disk, false))
        {
            RAISE(FSERR, ERR_ALREADY_EXISTS, false, "");
            return;
        }

        appendPFSChild(result.parent, newFile, pfs->disk);
    }

    writePFSNode(result.parent, result.parent->sector, pfs->disk);
    writePFSNode(newFile, pfs->lba, pfs->disk);
    pfs->lba++;
    updateSuperblock(pfs);
}

struct PFSNode* pfs_open(const char* path, Mode m, struct PFS* pfs) {
    bool err = false;
    struct PFSNode* node = resolvePFSPath(path, pfs->root, pfs->current, pfs->disk, &err);
    if (err) {
        RAISE(FSERR, ERR_RESOLVE, false, "Could not resolve path!");
        return NULL;
    }
    if (node == NULL) {
        RAISE(FSERR, ERR_COULD_NOT_OPEN, false, "Couldn't open file");
        return NULL;
    }

    node->mode = m;
    return node;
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

    print("LBA: ");
    print(intToString(pfs->lba));
    print("\n");
    pfs->lba++;

    appendPFSChild(node.parent, newFolder, pfs->disk);

    updateSuperblock(pfs);
}

void pfs_ls(const char* path, struct PFS* pfs) {
    bool err = false;
    struct PFSNode* result = resolvePFSPath(path, pfs->root, pfs->current, pfs->disk, &err); 

    if (err == true) {
        RAISE(FSERR, ERR_RESOLVE, false, "Resolve failed!");
        return;
    }
    if (result == NULL) {
        RAISE(MEMERR, ERR_NULLPTR, false, "Couldn't find any struct PFSNodes in memory!!");
        return;
    }
    if (result->type == File) {
        print(result->name);
        return;
    }

    if (result->type == Folder && result->has_children == false) {
        print("(empty)\n");
        return;
    }

    loadPFSNode(result, pfs->disk);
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


    reverse(dirs, (dir_size) * sizeof(struct PFSNode*));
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