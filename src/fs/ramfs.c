#include <fs/ramfs.h>

void ramfs_init(struct RamFS* ramfs)
{
    // print("RamFS::init()\n");

    ramfs->root = createNode("/", Folder, NULL, 0, NULL, NULL, NULL);

    if (ramfs->root == NULL)
        print("ramfs->root is NULL\n");
    else
        print("ramfs->root OK\n");
    
    ramfs->current = ramfs->root;

    if (ramfs->current == NULL)
        print("ramfs->current is NULL\n");
    else
        print("ramfs->current OK\n");
    
}


void ramfs_mkdir(const char *n, struct RamFS* ramfs)
{
    /*print("ramfs->root = ");
    print(hexToString((uint32_t)ramfs->root));
    print("\nramfs->current = ");
    print(hexToString((uint32_t)ramfs->current));
    print("\n");*/
    /*print("Creating folder: ");
    print(n);
    print("\n");
    */
    /*if (ramfs->current == NULL) {
        print("ramfs->current is NULL\n");
    }
    else {
        print("ramfs->current OK\n");
    }*/
    bool err = false;
    struct ParentResult p = resolveParent(n, ramfs->root, ramfs->current, &err);

    if (err) {
        RAISE(FSERR, ERR_PARENT_NOT_FOUND, false, n);
        return;
    }
    if (p.parent == NULL)
    {
        RAISE(MEMERR, ERR_NULLPTR, false, n);
        return;
    }
    struct FSNode* newDir = createNode(p.name, Folder, p.parent, 0, NULL, NULL, NULL);
    
   /* if (newDir == ramfs->current)
        print("newDir == ramfs->current\n");
    else
        print("newDir != ramfs->current\n");*/
    if (p.parent->firstChild == NULL)
    {
        p.parent->firstChild = newDir;
        return;
    }
    else
    {
        if (findNode(p.name, ramfs->current, p.parent, false))
        {
            RAISE(FSERR, ERR_ALREADY_EXISTS, false, p.name);
            return;
        }

        appendChild(p.parent, newDir);
    }
}

                                                                                            
void ramfs_ls(const char *n, struct RamFS* ramfs)
{
    // print("this = ");
    // print(hexToString((uint32_t)this));
    struct FSNode* dir = resolvePath(n, ramfs->root, ramfs->current);
    if (dir->firstChild == NULL)
    {
        print("(empty)\n");
        return;
    }
    struct FSNode *last = dir->firstChild;
    while (last)
    {
        print(last->name);
        if (last->type == Folder)
        {
            print("/");
        }

        if (dir->type == File)
        {
            print(dir->name);
            return;
        }
        print("\n");
        last = last->nextSibling;
    }
}

void ramfs_cd(const char *n, struct RamFS* ramfs)
{

    struct FSNode* dir = resolvePath(n, ramfs->root, ramfs->current);

    if (dir == NULL) {
        ramfs->current;
        return;
    }

    if (dir->type != Folder) {
        RAISE(FSERR, ERR_NOT_A_FOLDER, false, n);
        return;
    }

    ramfs->current = dir;
}

void ramfs_pwd(struct RamFS* ramfs)
{
    if (ramfs->current->parent == NULL)
    {
        print("/\n");
        return;
    }

    struct FSNode** dirs = NULL;
    size_t dir_size = 0;
    struct FSNode *dir = ramfs->current;
    while (dir->parent != NULL)
    {
        struct FSNode** temp_dirs = krealloc(dirs, (dir_size + 1) * sizeof(struct FSNode*));
        if (!temp_dirs) {
            return;
        }
        dirs = temp_dirs;
        dirs[dir_size] = dir; 
        dir = dir->parent;
        dir_size++;
    }


    reverse(dirs, (dir_size) * sizeof(struct FSNode*));
    size_t count = 0;
    while (count < dir_size)
    {
        struct FSNode *printme = dirs[count];
        print("/");
        print(printme->name);
        count++;
    }
    if (ramfs->current->type == Folder) {
        print("/");
    }
    print("\n");
    kfree(dirs);
}

void ramfs_create(const char *n, struct RamFS* ramfs)
{
    bool err = false;
    struct ParentResult p = resolveParent(n, ramfs->root, ramfs->current, &err);
    if (err) {
        RAISE(FSERR, ERR_RESOLVE, false, "");
        return;
    }
    if (p.parent == NULL) {
        ramfs->current;
        return;
    }


    struct FSNode *newFile = createNode(p.name, File, p.parent, 0, NULL, NULL, NULL);

    if (p.parent->firstChild == NULL)
    {
        p.parent->firstChild = newFile;
        return;
    }
    else
    {
        if (findNode(p.name, ramfs->current, p.parent, false))
        {
            RAISE(FSERR, ERR_ALREADY_EXISTS, false, "");
            return;
        }

        appendChild(p.parent, newFile);
    }
}

void ramfs_gettype(const char *n, struct RamFS* ramfs)
{
    struct FSNode* dir = resolvePath(n, ramfs->root, ramfs->current);
    if (dir == NULL)
    {
        ramfs->current;
        return;
    }

    switch (dir->type)
    {
    case File:
        print(dir->name);
        print(" is a file\n");
        break;
    default:
        print(dir->name);
        print(" is a folder\n");
        break;
    }
}

void ramfs_write(const char *filename, const char *content, bool overwrite, struct RamFS* ramfs)
{
    if (filename == NULL || content == NULL)
    {
        RAISE(GENERICERR, ERR_INVALID_ARGS, false, "");
        return;
    }

    struct FSNode* file = resolvePath(filename, ramfs->root, ramfs->current);

    if (file == NULL)
    {
        ramfs->current;
        return;
    }
    uint32_t len = 0;
    if (overwrite)
    {
        if (file->data != NULL)
        {
            kfree(file->data);
        }
        len = strlen(content);
        file->data = (char *)kmalloc(len + 1);
        /*print("data ptr: ");
        print(hexToString((uint32_t)fileToModify->data));
        print("\n");

        print("content ptr: ");
        print(hexToString((uint32_t)content));
        print("\n");*/
        if (file->data == NULL)
        {
            RAISE(GENERICERR, ERR_OUT_OF_MEMORY, false, "");
            return;
        }
        strcpy(file->data, content);
        file->size = len;
        /*print("direct read: ");
        print(fileToModify->data);
        print("\n");*/
    }
    else
    {
        uint32_t oldLen = 0;

        if (file->data != NULL)
        {
            oldLen = strlen(file->data);
        }

        uint32_t newLen = oldLen + strlen(content);

        char *temp = (char *)kmalloc(newLen + 1);

        if (temp == NULL)
        {
            RAISE(GENERICERR, ERR_OUT_OF_MEMORY, false, "");
            return;
        }

        temp[0] = '\0'; // important if old data is empty

        if (file->data != NULL)
        {
            stradd(temp, file->data, content);
            kfree(file->data);
        }
        else
        {
            strcpy(temp, content);
        }

        file->data = temp;
        file->size = newLen;
    }
}

void ramfs_read(const char *filename, struct RamFS* ramfs)
{
    if (filename == NULL)
    {
        RAISE(GENERICERR, ERR_INVALID_ARGS, false, "");
        return;
    }

    struct FSNode* file = resolvePath(filename, ramfs->root, ramfs->current);
    if (file == NULL)
    {
        ramfs->current;
        return;
    }

    if (file->type != File)
    {
        RAISE(FSERR, ERR_NOT_A_FILE, false, file->name);
        return;
    }

    if (file->data == NULL)
    {
        print("(Empty file)\n");
        return;
    }
    print(file->data);
    print("\n");
}

void ramfs_size(const char *filename, struct RamFS* ramfs)
{
    if (filename == NULL)
    {
        RAISE(GENERICERR, ERR_INVALID_ARGS, false, "");
        return;
    }
    struct FSNode* file = resolvePath(filename, ramfs->root, ramfs->current);

    if (file == NULL)
    {
        ramfs->current;
        return;
    }

    print("ramfs->current size of ");
    print(file->name);
    print(": ");
    print(intToString(file->size));
    print("\n");
    print("Unused bytes: ");
    print(intToString((4096 - 1) - file->size));
    print("\n");
}

void ramfs_rm(const char *filename, bool recursive, struct RamFS* ramfs)
{
    if (filename == NULL)
    {
        RAISE(GENERICERR, ERR_INVALID_ARGS, false, "");
        return;
    }

    struct FSNode *node = resolvePath(filename, ramfs->root, ramfs->current);

    if (node == NULL)
    {
        ramfs->current;
        return;
    }
    if (recursive && node->type == Folder)
    {
        ramfs_recursiveDestroy(node, ramfs);
        return;
    }
    if (node->type != File)
    {
        RAISE(FSERR, ERR_NOT_A_FILE, false, filename);
        return;
    }
    destroyNode(node);
}

void ramfs_rmdir(const char *dirname, struct RamFS* ramfs)
{
    if (dirname == NULL)
    {
        RAISE(GENERICERR, ERR_INVALID_ARGS, false, "");
        return;
    }

    struct FSNode *folderToRemove = resolvePath(dirname, ramfs->root, ramfs->current);
    if (folderToRemove == NULL)
    {
        ramfs->current;
        return;
    }

    if (folderToRemove->type != Folder)
    {
        RAISE(FSERR, ERR_NOT_A_FOLDER, false, dirname);
        return;
    }
    if (folderToRemove->firstChild != NULL)
    {
        RAISE(FSERR, ERR_DIRECTORY_NOT_EMPTY, false, dirname);
        return;
    }
    destroyNode(folderToRemove);
}

void ramfs_recursiveDestroy(struct FSNode *folder, struct RamFS* ramfs)
{

    struct FSNode *last = folder->firstChild;

    while (last)
    {
        struct FSNode *next = last->nextSibling;
        if (last->type == File)
        {
            destroyNode(last);
        }
        else if (last->type == Folder)
        {
            ramfs_recursiveDestroy(last, ramfs);
        }
        last = next;
    }
    destroyNode(folder);
}

void ramfs_rename(const char *name, const char *destiny, struct RamFS* ramfs)
{
    struct FSNode *node = resolvePath(name, ramfs->root, ramfs->current);
    if (node == NULL)
    {
        ramfs->current;
        return;
    }

    strcpy(node->name, destiny);
}

void ramfs_copy(const char *name, const char *destiny, struct RamFS* ramfs)
{
    struct FSNode *node = resolvePath(name, ramfs->root, ramfs->current);
    if (node == NULL && destiny == NULL)
    {
        RAISE(GENERICERR, ERR_INVALID_ARGS, false, "");
        return;
    }
    
    bool err = false;
    struct ParentResult dest = resolveParent(destiny, ramfs->root, ramfs->current, &err);
    if (err) {
        RAISE(FSERR, ERR_PARENT_NOT_FOUND, false, destiny);
        return;
    }

    if (node == NULL)
    {
        RAISE(FSERR, ERR_NOT_FOUND, false, name);
        return;
    }
    if (findNode(dest.name, ramfs->current, dest.parent, false) != NULL)
    {
        RAISE(FSERR, ERR_ALREADY_EXISTS, false, dest.name);
        return;
    }

    struct FSNode *newCopy = cloneNode(node, dest.parent);

    strcpy(newCopy->name, dest.name);
    if (dest.parent->firstChild == NULL)
    {
        dest.parent->firstChild = newCopy;
    }
    else
    {
        if (findNode(dest.name, ramfs->current, dest.parent, false))
        {
            RAISE(FSERR, ERR_ALREADY_EXISTS, false, dest.name);
            return;
        }

        appendChild(dest.parent, newCopy);
    }
}

void ramfs_find(const char *name, struct RamFS* ramfs)
{
    struct FSNode *node = resolvePath(name, ramfs->root, ramfs->current);
    if (node == NULL)
    {
        ramfs->current;
        return;
    }

    struct FSNode* dirs;
    size_t dir_size = 0;
    struct FSNode *dir = node;
    bool empty = true;
    while (dir->parent != NULL)
    {
        struct FSNode* temp_dirs = krealloc(dirs, (dir_size + 1) * sizeof(struct FSNode));
        if (!temp_dirs) {
            return;
        }
        dirs = temp_dirs;
        dirs[dir_size] = *dir; 
        dir = dir->parent;
        empty = false;
    }

    print("File or Folder found at: ");
    size_t count = 0;
    while (!empty)
    {
        reverse(dirs, (dir_size + 1) * sizeof(struct FSNode));
        struct FSNode *printme = &dirs[count];
        print("/");
        print(printme->name);
        count++;
    }
    if (dir->type == Folder)
    {
        print("/");
    }
    print("\n");
    kfree(dirs);
}
char *ramfs_getData(struct FSNode *node)
{
    if (node == NULL)
    {
        return NULL;
    }

    char *copiedData = NULL;
    if (node->data != NULL)
    {
        uint32_t len = strlen(node->data);
        copiedData = (char *)kmalloc(len + 1);
        strcpy(copiedData, node->data);
    }
    return copiedData;
}
