/*#include <fs/fsnode.h>
#include <memory.h>
#include <string.h>

struct FSNode *createNode(const char *n, Types t, struct FSNode *p, uint32_t s, char *d, struct FSNode *f, struct FSNode *ns)
{
    struct FSNode *node = (struct FSNode *)kmalloc(sizeof(struct FSNode));
    // print("kmalloc returned: ");
    // print(hexToString((uint32_t)node));
    // print("\n");
    for (int i = 0; i < NAMESIZE; i++)
    {
        node->name[i] = n[i];
    }

    node->data = NULL;

    if (d != NULL)
    {
        uint32_t len = strlen(d);
        node->data = (char *)kmalloc(len + 1);

        if (node->data != NULL)
        {
            strcpy(node->data, d);
            node->size = len;
        }
    }
    node->type = t;
    node->parent = p;
    node->firstChild = f;
    node->nextSibling = ns;
    node->size = s;
    return node;
}

void destroyNode(struct FSNode *node)
{
    struct FSNode *parent = node->parent;
    if (parent->firstChild == node)
    {
        parent->firstChild = node->nextSibling;
    }

    struct FSNode *prev = parent->firstChild;

    while (prev && prev->nextSibling != node)
        prev = prev->nextSibling;

    if (prev)
        prev->nextSibling = node->nextSibling;

    if (node->data != NULL)
    {
        kfree(node->data);
    }

    kfree(node);
}

struct FSNode *findNode(const char *name, struct FSNode* current, struct FSNode *dir, bool recursive)
{
    if (dir == NULL)
    {
        dir = current;
    }
    if (dir->firstChild == NULL)
    {
        return NULL;
    }

    struct FSNode *node = dir->firstChild;
    struct FSNode *foundit;
    while (node)
    {
        if (node->type == Folder && recursive)
        {
            foundit = findNode(name, current, node, true);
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

struct FSNode *cloneNode(struct FSNode *node, struct FSNode *parent)
{
    struct FSNode *copy =
        createNode(
            node->name,
            node->type,
            parent,
            node->size,
            node->data,
            NULL,
            NULL
        );

    if (node->type == Folder)
    {
        struct FSNode *child = node->firstChild;
        struct FSNode *lastCopy = NULL;

        while (child)
        {
            struct FSNode *childCopy =
                cloneNode(child, copy);

            if (copy->firstChild == NULL)
                copy->firstChild = childCopy;
            else
                lastCopy->nextSibling = childCopy;

            lastCopy = childCopy;
            child = child->nextSibling;
        }
    }

    return copy;
}


bool appendChild(struct FSNode* parent, struct FSNode* child)
{
    if (parent == NULL || child == NULL)
        return false;

    if (parent->firstChild == NULL)
    {
        parent->firstChild = child;
        return true;
    }

    struct FSNode* last = parent->firstChild;

    while (last->nextSibling)
        last = last->nextSibling;

    last->nextSibling = child;
    return true;
}*/