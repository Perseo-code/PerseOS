/*#include <fs/fsresolver.h>

struct FSNode* resolvePath(const char *path, struct FSNode* root, struct FSNode* current)
{
    struct FSNode *node;

    if (path[0] == '/')
    {
        node = root;
        path++; // Skip the leading '/'
    }
    else
    {
        node = current;
    }

    char component[NAMESIZE];

    while (*path != '\0')
    {
        // Skip repeated slashes
        while (*path == '/')
            path++;

        if (*path == '\0')
            break;

        // Read one path component
        int i = 0;

        while (*path != '\0' && *path != '/')
        {
            if (i < NAMESIZE - 1)
                component[i++] = *path;

            path++;
        }

        component[i] = '\0';
        if (streq(component, "."))
        {
            continue;
        }

        if (streq(component, ".."))
        {
            if (node->parent != NULL)
                node = node->parent;

            continue;
        }
        // Find this child inside the current node
        node = findNode(component, current, node, false);

        if (node == NULL)
            return NULL;
    }

    return node;
}

struct ParentResult resolveParent(const char* path, struct FSNode* root, struct FSNode* current, bool *err) {
    *err = false;
    if (path == NULL || *path == '\0') {
        *err = true;
        return (struct ParentResult){};
    }

    struct FSNode *node;
    struct ParentResult result;
    memset(&result, 0, sizeof(struct ParentResult));
    //print("err = ");
    //print(err ? "true\n" : "false\n");
    if (path[0] == '/')
    {
        node = root;
        path++; // Skip the leading '/'
        if (*path == '\0')
        {
            result.parent = root;
            result.name[0] = '\0';   // No final component
            return result;
        }
    }
    else
    {
        node = current;
    }

    char component[NAMESIZE];
    while (*path != '\0')
    {
        /*print("PATH: ");
        print(path);
        print("\n");*/
        
        // Skip repeated slashes
        /*while (*path == '/')
            path++;

        // Read one path component
        int i = 0;

        while (*path != '\0' && *path != '/')
        {
            if (i < NAMESIZE - 1)
                component[i++] = *path;

            path++;
        }

        component[i] = '\0';

        /*print("COMPONENT: ");
        print(component);
        print("\n");*/
        /*if (streq(component, "."))
        {
            continue;
        }

        if (streq(component, ".."))
        {
            if (node->parent != NULL)
                node = node->parent;

            continue;
        }

        while (*path == '/')
            path++;

        if (*path == '\0') {
            /*print("Last component: '");
            print(component);
            print("'\n");*/

           /*result.parent = node;

            memcpy(result.name, component, NAMESIZE);
            result.name[NAMESIZE - 1] = '\0';

            /*print("Returning name: '");
            print(result.name);
            print("'\n");*/
    /*
            return result;
        }
        
        // Find this child inside the current node
        node = findNode(component, current, node, false);
        //print(intToString(err));
        if (node == NULL) {
            /*print("The parent directory does not exist\n");*/
            /**err = true;
            return (struct ParentResult){};
        }
        
        if (node->type != Folder) {
            *err = true;
            return (struct ParentResult){};
        }
    }
    /*print("COMPONENT: ");
    print(component);*/
    /**err = true;
    return (struct ParentResult){};
}


struct PFSNode* resolvePFSPath(const char* path, struct PFSNode* root, struct PFSNode* current, struct ATA* disk, bool *err) {
    if (root == NULL || current == NULL) {
        RAISE(FSERR, ERR_NULLPTR, false, "Root or current are null pointers");
        return NULL;
    }
    if (path == NULL) {*err = true; print("Path is nullptr\n"); return NULL;}

    struct PFSNode* node = (path[0] == '/') ? root : current;

    char component[NAMESIZE];

    while (*path != '\0') { // As long as the path text hasn't finished
        while (*path == '/') path++;
        if (*path == '\0') break;

        int i = 0;
        while (*path != '\0' && *path != '/') {
            if (i < NAMESIZE - 1) {
                component[i++] = *path;
            }
            path++;
        }
        component[i] = '\0';

        // Alternative routes (. (this folder), ..(previous folder))
        if (streq(component, ".")) {
            continue;
        }

        if (streq(component, "..")) {
            if (node->parent != NULL) {
                node = node->parent;
            }
            continue;
        }

        if (node->type == Folder) {
            loadPFSNode(node, disk); // If the node turns out to be a folder, it automatically loads.
        }
        node = findPFSNode(component, node, disk, false); // Try to find the node
        if (node == NULL) {
            print("Node is nullptr\n");
            *err = true;
            return NULL; // If it fails, returns nullptr.
        }
    }

    return node;
}

struct PFSParentResult resolvePFSParent(const char* path, struct PFSNode* root, struct PFSNode* current, struct ATA* disk) {
    struct PFSParentResult res;
    memset(&res, 0, sizeof(struct PFSParentResult));
    res.err = false;
    res.err = false;
    if (path == NULL || *path == '\0') {
        res.err = true;
        return (struct PFSParentResult){.err = true};
    }

    struct PFSNode* node = (path[0] == '/') ? root : current;
    

    if (path[0] == '/' && (path[1] == '\0' || (path[1] == '/' && path[2] == '\0'))) {
        res.parent = root;
        res.name[0] = '\0';
        return res;
    }

    char component[NAMESIZE];
    char last_component[NAMESIZE];
    last_component[0] = '\0';

    while (*path != '\0') {
        while (*path == '/') path++;
        if (*path == '\0') break;

        int i = 0;
        while (*path != '\0' && *path != '/') {
            if (i < NAMESIZE - 1) {
                component[i++] = *path;
            }
            path++;
        }
        component[i] = '\0';

        if (streq(component, ".")) continue;

        if (streq(component, "..")) {
            if (node->parent != NULL) node = node->parent;
            continue;
        }

        const char* next_check = path;
        while (*next_check == '/') next_check++;

        if (*next_check == '\0') {
            res.parent = node;
            memcpy(res.name, component, NAMESIZE);
            res.name[NAMESIZE - 1] = '\0';
            return res;
        }

        loadPFSNode(node, disk);
        node = findPFSNode(component, node, disk, false);

        if (node == NULL || node->type != Folder) {
            res.err = true;
            return res;
        }
    }

    res.err = true;
    return (struct PFSParentResult){};
}
*/