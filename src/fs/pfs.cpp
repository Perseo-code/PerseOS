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

    return result;
}

void writePFSNode(PFSNode* node, uint32_t& lba, ATA* disk) {
    if (node == nullptr) return;

    uint8_t* raw = encodePFSNode(node);
    if (raw == nullptr) return;

    disk->write28(node->sector, raw);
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
    writePFSNode(node.parent, lba, disk);
    print("Writing new children...\n");
    writePFSNode(newFolder, lba, disk);
}

void PFS::ls(const char* path) {
    print(hexToString((uint32_t)root));
    print(hexToString((uint32_t)current));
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

    if (result->type == Folder && result->child == nullptr) {
        print("(empty)\n");
        return;
    }
    PFSNode* last = result->child;
    while (last) {
        print("Printing name...\n");
        print(last->name);
        if (last->type == Folder) {
            print("/");
        }
        print("\n");
        last = last->nextSibling;
    }
}