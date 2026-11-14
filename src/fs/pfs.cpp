#include <fs/pfs.hpp>
#include <fs/fsresolver.hpp>
#include <error/error.hpp>
#include <drivers/vga/vga.hpp>
using namespace FS;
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
PFSNode* createPFSNode(Types type, const char* name, bool extension, PFSNode* parent, Mode mode, uint32_t lba, ATA* disk) {
    PFSNode* result = (PFSNode*)kmalloc(sizeof(PFSNode));
    if (result == nullptr) {
        return nullptr;
    }
    if (parent != nullptr) {
        print("Parent isn't nullptr\n");
        result->has_children = false;
        print("Appending child\n");
        appendPFSChild(parent, result, disk);
    } else {
        print("Parent is nullptr. This can only be done with root\n");
        result->parent = nullptr;
        result->has_children = false;
        result->parent_sector = 0;
        result->sibling_sector = 0;
    }
    result->type = type;
    strcpy(result->name, name);
    result->name_size = strlen(name) + 1;
    result->file_size = 0;
    result->extension = extension;
    result->sector = lba;
    result->child_sector = 0;
    result->children_loaded = false;
    result->mode = mode;
    return result;
}

uint8_t* encodePFSNode(PFSNode* node) {
    uint8_t* result = (uint8_t*)kmalloc(SECTOR_SIZE);
    memset(result, 0, SECTOR_SIZE);
    size_t length = node->name_size;
    int i = 0;
    for (; i < length && i < MAX_NAMESIZE; i++) {
        result[i] = (uint8_t)node->name[i];
    }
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
    return result;
}

PFSNode* decodePFSNode(const uint8_t* metadata) {
    PFSNode* result = (PFSNode*)kmalloc(sizeof(PFSNode));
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
    while (i < result->name_size - 1) {
        result->name[i] = metadata[i];
        i++;
    }

    result->name[i] = '\0';
    result->child = nullptr;
    result->parent = nullptr;
    result->nextSibling = nullptr;

    return result;
}

PFSNode* findPFSNode(const char* name, PFSNode* dir, ATA* disk, bool recursive) {
    if (dir == nullptr)
        return nullptr;
    
    
    loadPFSNode(dir, disk);

    if (dir->child == nullptr) {print("PFSFind is returning nullptr\n"); return nullptr;}
    PFSNode *node = dir->child;
    PFSNode *foundit;
    while (node)
    {
        if (node->type == Folder && recursive)
        {
            foundit = findPFSNode(name, node, disk, true);
            if (foundit != nullptr)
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

    print("PFSFind is returning nullptr due to not finding the requested node\n");
    return nullptr;
}

void loadPFSNode(PFSNode* parent, ATA* disk) {
    if (parent == nullptr) {print("Node is null pointer"); return;}
    if (parent->children_loaded) {print("Already loaded\n"); return;}
    if (!parent->has_children) {print("this node does not have children"); return;} 
    if (parent->child_sector == 0) {print("This parent does not have a valid children sector"); return;}
    print("It reaches load pfs node\n");
    uint32_t lba = parent->child_sector;
    uint8_t* raw = (uint8_t*)kmalloc(SECTOR_SIZE);
    if (raw == nullptr) return;
    disk->read28(lba, raw);
    PFSNode* child = decodePFSNode(raw);
    if (child == nullptr) {
        parent->children_loaded = false;
        kfree(raw);
        return;
    }
    parent->child = child;
    child->parent = parent;
    while (child->sibling_sector != 0) {
        lba = child->sibling_sector;
        disk->read28(lba, raw);
        child->nextSibling = decodePFSNode(raw);
        if (child->nextSibling == nullptr) break;
        child->nextSibling->parent = child->parent;
        child = child->nextSibling;
    }
    parent->children_loaded = true;
    kfree(raw);
    print("It ends loadPFSNode");
}

void freePFSNode(PFSNode* node) {
    if (node->parent == nullptr) {
        return;
    }
    if (node->extension == true) {
        kfree(node->extension_child);
    }
    PFSNode* parent = node->parent;
    if (parent->child == node) {
        parent->child = node->nextSibling;
        kfree(node);
        return;
    }
    PFSNode* prev = parent->child;
    while (prev && prev->nextSibling != node) {
        prev = prev->nextSibling;
    }

    if (prev)
        prev->nextSibling = node->nextSibling;
    
    kfree(node);
}

bool appendPFSChild(PFSNode* parent, PFSNode* child, ATA* disk) {
    if (parent == nullptr || child == nullptr)
        return false;
    
    loadPFSNode(parent, disk);

    print("Setting up parent\n");
    child->parent = parent;
    print("Writing parent's sector\n");
    child->parent_sector = parent->sector;
    print("Next sibling\n");
    child->nextSibling = nullptr;
    print("Sibling sector is zero\n");
    child->sibling_sector = 0;
    print("Checking if the child is valid\n");
    if (parent->child == nullptr)
    {
        print("Has children = true");
        parent->has_children = true;
        print("parent's child is selected child\n");
        parent->child = child;
        print("Setting child's sector\n");
        parent->child_sector = child->sector;
        print("Encoding...\n");
        uint8_t* raw_parent = encodePFSNode(parent);
        uint8_t* raw_child = encodePFSNode(child);
        disk->write28(parent->sector, raw_parent);
        disk->write28(child->sector, raw_child);
        kfree(raw_parent);
        kfree(raw_child);
        return true;
    }

    print("False: checking last\n");
    PFSNode* last = parent->child;
    print("Adding next sibling\n");
    print(last == nullptr ? "Last is nullptr" : "Last isn't nullptr");

    while (last->nextSibling != nullptr) {
        last = last->nextSibling;
    }
    print("Sibling's sector\n");
    last->sibling_sector = child->sector; 
    last->nextSibling = child;
    uint8_t* raw_last = encodePFSNode(last);
    uint8_t* raw_child = encodePFSNode(child);
    disk->write28(last->sector, raw_last);
    disk->write28(child->sector, raw_child);
    kfree(raw_last);
    kfree(raw_child);
    return true;
}

void writePFSNode(PFSNode* node, uint32_t& lba, ATA* disk) {
    if (node == nullptr) return;

    uint8_t* raw = encodePFSNode(node);
    if (raw == nullptr) return;

    disk->write28(lba, raw);
    node->sector = lba;
    kfree(raw);
}

uint8_t* encodeSuperblock(PFSSuperblock* block) {
    uint8_t* result = (uint8_t*)kmalloc(SECTOR_SIZE);
    int i = 0;
    WRITE_U32_LE(result, i, block->magic);
    i += 4;
    WRITE_U32_LE(result, i, block->version);
    i += 4;
    WRITE_U32_LE(result, i, block->root_lba);
    i += 4;
    WRITE_U32_LE(result, i, block->total_sectors);
    return result;
}

PFSSuperblock* decodeSuperblock(const uint8_t* metadata) {
    PFSSuperblock* result = (PFSSuperblock*)kmalloc(sizeof(PFSSuperblock));
    int i = 0;
    result->magic = READ_U32_LE(metadata, i);
    i += 4;
    result->version = READ_U32_LE(metadata, i);
    i += 4;
    result->root_lba = READ_U32_LE(metadata, i);
    i += 4;
    result->total_sectors = READ_U32_LE(metadata, i);
    return result;
}

void PFS::format() {
    print("Starting format.\n");
    print("Creating Superblock...");
    superblock = createSuperBlock(2, disk->getTotalSectors());
    print(" Done\n");
    print("Creating root...");
    lba = 2;
    root = createPFSNode(Folder, "/", false, nullptr, ReadWrite, lba, disk);
    print(" Done\n");
    print("Encoding superblock...");
    uint8_t* buffer = encodeSuperblock(superblock);
    print(" Done\n");
    print("Writing superblock to disk...");
    disk->write28(1, buffer);
    print(" Done\n");
    print("Writing root folder to disk...");
    writePFSNode(root, lba, disk);
    print(" Done\n");
    kfree(superblock);
    kfree(root);
    superblock = nullptr;
    root = nullptr;
    current = nullptr;
    lba++;
}

void PFS::mount() {
    if (superblock != nullptr && root != nullptr && current != nullptr) {
        print("Already mounted.\n");
        return;
    }
    print("Starting mount\n");
    lba = 1;
    uint8_t* buffer = (uint8_t*)kmalloc(SECTOR_SIZE);
    if (buffer == nullptr) {
        return;
    }
    print("Reading superblock metadata...");
    disk->read28(lba, buffer);
    print(" Done\n");
    print("Decoding superblock...");
    superblock = decodeSuperblock(buffer);
    print(" Done\n");
    if (superblock->magic != PFS_MAGIC) {superblock->valid = false; return;}
    lba++;
    print("Reading root...");
    disk->read28(superblock->root_lba, buffer);
    print(" Done\n");
    print("Decoding root...");
    root = decodePFSNode(buffer);
    print(" Done\n");
    current = root;
    print("Loading root folder to RAM...");
    loadPFSNode(root, disk);
    print(" Done\n");
    print("Mounted successfully!\n");
}

void PFS::printData() {
    print("Getting superblock info...\n");
    print("Magic: ");
    print(hexToString(superblock->magic));
    print("\n");
    print("All sectors: ");
    print(intToString(superblock->total_sectors));
    print("\n");
    print("Root sector: ");
    print(intToString(superblock->root_lba));
    print("\n");
    print("Getting root info...\n");
    print("Has children: ");
    print(root->has_children ? "true" : "false");
    print("\n");
    print("Children Loaded: ");
    print(root->children_loaded ? "true" : "false");
    print("\n");
}

void PFS::create(const char* path, Mode mode) {
    PFSParentResult result = resolvePFSParent(path, root, current, disk);
    if (result.err == true) {
        RAISE(FSError, ERR_RESOLVE, false, "Could not resolve the path to the parent");
        return;
    }
    if (result.parent == nullptr) {
        RAISE(FSError, ERR_NULLPTR, false, "The path does not exist");
        return;
    }

    PFSNode* newFile = createPFSNode(File, result.name, false, nullptr, mode, lba, disk);
    if (result.parent->child == nullptr)
    {
        result.parent->child = newFile;
    }
    else
    {
        if (findPFSNode(result.name, result.parent, disk, false))
        {
            RAISE(FSError, ERR_ALREADY_EXISTS, false, "");
            return;
        }

        appendPFSChild(result.parent, newFile, disk);
    }

    writePFSNode(result.parent, lba, disk);
    writePFSNode(newFile, lba, disk);
}

PFSNode* PFS::open(const char* path, Mode m) {
    bool err = false;
    PFSNode* node = resolvePFSPath(path, root, current, disk, &err);
    if (err) {
        RAISE(FSError, ERR_RESOLVE, false, "Could not resolve path!");
        return nullptr;
    }
    if (node == nullptr) {
        RAISE(FSError, ERR_COULD_NOT_OPEN, false, "Couldn't open file");
        return nullptr;
    }

    node->mode = m;
    return node;
}

void PFS::mdir(const char* path, Mode mode) {
    PFSParentResult node = resolvePFSParent(path, root, current, disk);
    if (node.err) {
        RAISE(FSError, ERR_RESOLVE, false, "Resolve failed");
        return;
    }
    if (node.parent == nullptr) {
        RAISE(FSError, ERR_NULLPTR, false, "The parent of the specified file does not exist");
        return;
    }

    print("Creating NewFolder...\n");
    PFSNode* newFolder = createPFSNode(Folder, node.name, false, node.parent, mode, lba, disk);
    if (newFolder == nullptr) {
        RAISE(FSError, ERR_NULLPTR, false, "Couldn't create new folder");
        return;
    }
    print("Checking parent's child\n");
    if (node.parent->child == nullptr) {
        node.parent->child = newFolder;
    } else {
        print("Finding...\n");
        if (findPFSNode(node.name, node.parent, disk)) {
            RAISE(FSError, ERR_ALREADY_EXISTS, false, "The folder already exists. Name it differently");
            return;
        }
        print("Appending...\n");
        appendPFSChild(node.parent, newFolder, disk);
    }

    print("Writing new parent version...\n");
    writePFSNode(node.parent, node.parent->sector, disk);
    print("Writing new children...\n");
    writePFSNode(newFolder, newFolder->sector, disk);
    lba += 1;
}

void PFS::ls(const char* path) {
    print(hexToString((uint32_t)root));
    print("\n");
    print(hexToString((uint32_t)current));
    print("\n");
    print(root ? "Root is not a null pointer\n" : "Root is a null pointer\n");
    print(current ? "Current is not a null pointer\n" : "Current is a null pointer\n");
    bool err = false;
    PFSNode* result = resolvePFSPath(path, root, current, disk, &err); 
    if (err == true) {
        RAISE(FSError, ERR_RESOLVE, false, "Resolve failed!");
        return;
    }
    if (result == nullptr) {
        RAISE(FSError, ERR_NULLPTR, false, "Couldn't find any PFSNodes in memory!!");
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

    uint8_t* raw = (uint8_t*)kmalloc(SECTOR_SIZE);
    disk->read28(result->child_sector, raw);
    if (raw == nullptr) {
        kfree(raw);
        return;
    }
    PFSNode* last = decodePFSNode(raw);
    while (last) {
        print(last->name);
        if (last->type == Folder) {
            print("/");
        }
        print("\n");
        kfree(raw);
        raw = (uint8_t*)kmalloc(SECTOR_SIZE);
        disk->read28(result->child_sector, raw);
        if (raw == nullptr) {
            kfree(raw);
            return;
        }
        last = decodePFSNode(raw);
        print("It reaches this");
    }
}