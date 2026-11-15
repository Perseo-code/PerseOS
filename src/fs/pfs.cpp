#include <fs/pfs.hpp>
#include <fs/fsresolver.hpp>
#include <error/error.hpp>
#include <drivers/vga/vga.hpp>
#include <stack.hpp>
using namespace FS;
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
PFSNode* createPFSNode(Types type, const char* name, bool extension, PFSNode* parent, Mode mode, uint32_t lba, ATA* disk) {
    PFSNode* result = (PFSNode*)kmalloc(sizeof(PFSNode));
    if (result == nullptr) {
        return nullptr;
    }

    memset(result, 0, sizeof(PFSNode));
    if (parent == nullptr) {
        result->parent = nullptr;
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

uint8_t* encodePFSNode(PFSNode* node) {
    print("A");
    uint8_t* result = (uint8_t*)kmalloc(SECTOR_SIZE);
    print("B");
    if (result == nullptr) return nullptr;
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

PFSNode* decodePFSNode(const uint8_t* metadata) {
    PFSNode* result = (PFSNode*)kmalloc(sizeof(PFSNode));
    if (result == nullptr) return nullptr;
    memset(result, 0, sizeof(PFSNode));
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
    result->child = nullptr;
    result->parent = nullptr;
    result->nextSibling = nullptr;
    result->children_loaded = false;
    result->extension_child = nullptr;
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
    print("A\n");
    if (parent == nullptr) {return;}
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
    print("F\n");
    while (child->sibling_sector != 0) {
        if (lba > 0x0FFFFFFF) break;
        lba = child->sibling_sector;
        disk->read28(lba, raw);
        child->nextSibling = decodePFSNode(raw);
        if (child->nextSibling == nullptr) break;
        child->nextSibling->parent = child->parent;
        child = child->nextSibling;
    }
    print("G\n");
    parent->children_loaded = true;
    kfree(raw);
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
    print("A\n");
    if (parent == nullptr || child == nullptr)
        return false;
    
    loadPFSNode(parent, disk);

    child->parent = parent;
    child->parent_sector = parent->sector;
    child->nextSibling = nullptr;
    child->sibling_sector = 0;
    if (parent->child == nullptr)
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
        print(child == nullptr ? "Child is nullptr" : "Child isn't nullptr");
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
        disk->write28(parent->sector, raw_parent);
        print("F\n");
        disk->write28(child->sector, raw_child);
        print("G\n");
        kfree(raw_parent);
        kfree(raw_child);
        print("H\n");
        return true;
    }
    PFSNode* last = parent->child;
    uint32_t previous = 0;
    while (last->nextSibling != nullptr) {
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
    disk->write28(last->sector, raw_last);
    print("F");
    print("\n");
    disk->write28(child->sector, raw_child);
    print("G");
    print("\n");
    kfree(raw_last);
    kfree(raw_child);
    print("H\n");
    return true;
}

void writePFSNode(PFSNode* node, uint32_t& sector, ATA* disk) {
    if (node == nullptr) return;
    node->sector = sector;
    uint8_t* raw = encodePFSNode(node);
    
    if (raw == nullptr) return;

    disk->write28(sector, raw);
    kfree(raw);
}

uint8_t* encodeSuperblock(PFSSuperblock* block) {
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
    i += 4;
    result->total_written_sectors = READ_U32_LE(metadata, i);
    return result;
}

void PFS::updateSuperblock() {
    superblock->total_written_sectors = lba;
    uint8_t* buffer = encodeSuperblock(superblock);
    disk->write28(1, buffer);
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
    if (superblock->magic != PFS_MAGIC) {superblock->valid = false; print("The superblock's magic isn't valid\n"); return;}
    lba++;
    print("Reading root...");
    disk->read28(lba, buffer);
    print(" Done\n");
    print("Decoding root...");
    root = decodePFSNode(buffer);
    print(" Done\n");
    current = root;
    print("Loading root folder to RAM...");
    loadPFSNode(root, disk);
    print(" Done\n");
    print("Mounted successfully!\n");
    lba = superblock->total_written_sectors;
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
    print("Current Sector: ");
    print(intToString(superblock->total_written_sectors));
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

    writePFSNode(result.parent, result.parent->sector, disk);
    writePFSNode(newFile, lba, disk);
    lba++;
    this->updateSuperblock();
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

    if (findPFSNode(node.name, node.parent, disk)) {
        RAISE(FSError, ERR_ALREADY_EXISTS, false, "The folder already exists. Name it differently");
        return;
    }

    PFSNode* newFolder = createPFSNode(Folder, node.name, false, node.parent, mode, lba, disk);
    if (newFolder == nullptr) {
        RAISE(FSError, ERR_NULLPTR, false, "Couldn't create new folder");
        return;
    }

    print("LBA: ");
    print(intToString(lba));
    print("\n");
    lba++;

    appendPFSChild(node.parent, newFolder, disk);

    this->updateSuperblock();
}

void PFS::ls(const char* path) {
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

    loadPFSNode(result, disk);
    PFSNode* last = result->child;
    while (last) {
        print(last->name);
        if (last->type == Folder) {
            print("/");
        }
        print("\n");
        last = last->nextSibling;
    }
}

void PFS::getSectorData(uint32_t sector) {
    uint8_t* data = (uint8_t*)kmalloc(SECTOR_SIZE);
    disk->read28(sector, data);
    if (data == nullptr) {
        kfree(data);
        print("Unknown Sector\n");
        return;
    }
    
    PFSNode* node = decodePFSNode(data);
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

void PFS::cd(const char* path) {
    bool err = false;
    PFSNode* target = resolvePFSPath(path, root, current, disk, &err);
    if (err) {
        RAISE(FSError, ERR_NOT_FOUND, false, path);
        return;
    }

    if (target == nullptr) {
        RAISE(FSError, ERR_NOT_FOUND, false, "Target is null pointer");
        return;
    }

    if (target->type != Folder) {
        RAISE(FSError, ERR_NOT_A_FOLDER, false, "");
        return;
    }
    
    current = target;
}

void PFS::pwd()
{
    if (current->parent == nullptr)
    {
        print("/");
        return;
    }

    Stack<PFSNode *, 64> dirs;
    PFSNode *dir = current;
    while (dir->parent != nullptr)
    {
        dirs.push(dir);
        dir = dir->parent;
    }

    while (!dirs.empty())
    {
        PFSNode *printme = dirs.pop();
        print("/");
        print(printme->name);
    }
    print("/");
    print("\n");
}