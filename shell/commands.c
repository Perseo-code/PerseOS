#include "commands.h"
#include <string.h>
#include <error/error.h>
#include <stddef.h>

struct RamFS* ramfs;


void tokenize(ParsedCommand* pcmd)
{
    pcmd->argc = 0;

    int i = 0;
    bool inQuotes = false;

    while (pcmd->args[i] != '\0')
    {
        while (pcmd->args[i] == ' ')
            i++;

        if (pcmd->args[i] == '\0')
            return;

        if (pcmd->argc >= MAX_ARGS)
        {
            RAISE(SHELLERR, ERR_TOO_MANY_ARGS, true, NULL);
            return;
        }

        int j = 0;

        while (pcmd->args[i] != '\0')
        {
            if (pcmd->args[i] == '"')
            {
                inQuotes = !inQuotes;
                i++;
                continue;
            }

            if (pcmd->args[i] == ' ' && !inQuotes)
                break;

            if (j < MAX_ARG_LENGTH - 1)
            {
                pcmd->argv[pcmd->argc][j++] = pcmd->args[i];
            }

            i++;
        }

        if (inQuotes)
        {
            RAISE(SHELLERR, ERR_MISSING_QUOTE, true, NULL);
            return;
        }

        pcmd->argv[pcmd->argc][j] = '\0';
        pcmd->argc++;

        if (pcmd->args[i] == ' ')
            i++;
    }
}



ParsedCommand cmd_cutter(const char* command)
{
    ParsedCommand result = {0};

    uint32_t i = 0;

    // Copy command name.
    while (command[i] && command[i] != ' ')
    {
        if (i >= sizeof(result.cmd) - 1)
        {
            RAISE(SHELLERR, ERR_COMMAND_TOO_LONG, true, NULL);
            return result;
        }

        result.cmd[i] = command[i];
        i++;
    }

    result.cmd[i] = '\0';

    // Skip spaces.
    while (command[i] == ' ')
        i++;

    // Copy arguments.
    uint32_t j = 0;

    while (command[i])
    {
        if (j >= sizeof(result.args) - 1)
        {
            RAISE(SHELLERR, ERR_COMMAND_TOO_LONG, true, NULL);
            return result;
        }

        result.args[j++] = command[i++];
    }

    result.args[j] = '\0';

    tokenize(&result);

    return result;
}


bool is_ramfs = true;
bool mounted = false;
struct PFS* pfs;
void help(ParsedCommand* n)
{
    print("Commands:\n");

    for (int i = 0; i < CMDS; i++)
    {
        size_t name_size = strlen(commands[i].name);
        size_t desc_size = strlen(commands[i].description);

        size_t buffer_size = name_size + 4 + desc_size + 1;

        char* buffer = kmalloc(buffer_size);
        if (!buffer)
            return;

        memset(buffer, 0, buffer_size);

        strcpy(buffer, commands[i].name);
        join(buffer, " -> ", buffer_size, name_size);
        join(buffer, commands[i].description, buffer_size, name_size + 4);

        print(buffer);
        print("\n");

        kfree(buffer);
    }
}

void man(ParsedCommand* name)
{
    int i;

    for (i = 0; i < CMDS; i++)
    {
        if (streq(commands[i].name, name->argv[0]))
            break;
    }

    if (i == CMDS)
    {
        print("The command ");
        print(name->argv[0]);
        print(" does not exist\n");
        return;
    }

    size_t name_size = strlen(commands[i].name);
    size_t desc_size = strlen(commands[i].description);

    size_t buffer_size = name_size + 4 + desc_size + 1;

    char* buffer = kmalloc(buffer_size);
    if (!buffer)
    {
        print("Failed to allocate memory\n");
        return;
    }

    memset(buffer, 0, buffer_size);

    strcpy(buffer, commands[i].name);

    if (!join(buffer, " -> ", buffer_size, name_size) ||
        !join(buffer, commands[i].description, buffer_size, name_size + 4))
    {
        print("Failed to construct command description\n");
        kfree(buffer);
        return;
    }

    print(buffer);
    print("\n");

    kfree(buffer);
}

void echo(ParsedCommand* whattoprint) {
    print(whattoprint->args);
    print("\n");
}

void mem(ParsedCommand* n) {
    struct BlockHeader* last = firstBlock;
    struct BlockHeader* before;
    uint32_t usedBlocks = 0;
    uint32_t freeBlocks = 0;
    uint32_t blocks = 0;
    uint32_t usedBytes = 0;
    uint32_t freeBytes = 0;
    while (last) {
        if (last->free) {
            freeBlocks++;
            freeBytes += last->size;
        } else {
            usedBlocks++;
            usedBytes += last->size;
        }
        blocks++;
        before = last;
        last = last->next;
    }

    print("Current Block Address: ");
    print(hexToString((uintptr_t)before));
    print("\n");
    print("Used blocks: ");
    print(intToString(usedBlocks));
    print("\n");
    print("Free blocks: ");
    print(intToString(freeBlocks));
    print("\n");
    print("Used bytes: ");
    print(intToString(usedBytes));
    print("\n");
    print("Free bytes: ");
    print(intToString(freeBytes));
    print("\n");
}

void get_millis(ParsedCommand* n) {
    print(intToString(getGlobalTimer()));
    print("\n");
}

void get_seconds(ParsedCommand* n) {
    print(intToString(seconds()));
    print("\n");
}

void version(ParsedCommand* n) {
    println("PerseOS v0.4 (Phi)");
    println("Persistent Filesystem Update");
}

void clear(ParsedCommand* n) {
    clean_screen();
}

void list(ParsedCommand* n) {
    if (is_ramfs) {
        ramfs_ls(n->argv[0], ramfs);
    } else {
        pfs_ls(n->argv[0], pfs);
    }
}

void format(ParsedCommand* n) {
    pfs_format(pfs);
}

void mount(ParsedCommand* n) {
    if (!mounted) pfs_mount(pfs);
    is_ramfs = false;
    mounted = true;
}

void umount(ParsedCommand* n) {
    is_ramfs = true;
}

void makedir(ParsedCommand* n) {
    if (is_ramfs) {
        ramfs_mkdir(n->argv[0], ramfs);
    } else {
        pfs_mdir(n->argv[0], ReadWrite, pfs);
    }
}

void changedir(ParsedCommand* n) {
    if (is_ramfs) {
        ramfs_cd(n->argv[0], ramfs);
    } else {
        pfs_cd(n->argv[0], pfs);
    }
}

void yourpath(ParsedCommand*) {
    if (is_ramfs) {
        ramfs_pwd(ramfs);
    } else {
        pfs_pwd(pfs);
    }
}

void createFile(ParsedCommand* n) {
    if (is_ramfs) {
        ramfs_create(n->argv[0], ramfs);
    } else {
        pfs_create(n->argv[0], ReadWrite, pfs);
    }
}

void type(ParsedCommand* n) {
    ramfs_gettype(n->argv[0], ramfs);
}

void write(ParsedCommand* n) {
    bool _override = false;
    if (streq(n->argv[2], "true")) _override = true;
    if (is_ramfs) {
        ramfs_write(n->argv[0], n->argv[1], _override, ramfs);
    } else {
        pfs_write(n->argv[0], n->argv[1], _override, pfs);
    }
}

void read(ParsedCommand* n) {
    if (is_ramfs) {
        ramfs_read(n->argv[0], ramfs);
    } else {
        pfs_read(n->argv[0], ReadOnly, pfs);
    }
}

void size(ParsedCommand* n) {
    if (is_ramfs) {
        ramfs_size(n->argv[0], ramfs);
    } else {

    }
}

void remove(ParsedCommand* n) {
    bool recursive = streq(n->argv[1], "r");
    if (is_ramfs) {
        ramfs_rm(n->argv[0], recursive, ramfs);
    } else {
        pfs_rm(n->argv[0], pfs, recursive);
    }
}

void removeDir(ParsedCommand* n) {
    if (is_ramfs) {
        ramfs_rmdir(n->argv[0], ramfs);
    } else {
        pfs_rmdir(n->argv[0], pfs);
    }
}

void move(ParsedCommand* n) {
    if (is_ramfs) {
        ramfs_rename(n->argv[0], n->argv[1], ramfs);
    } else {
        pfs_mv(n->argv[0], n->argv[1], pfs);
    }
}

void copy(ParsedCommand* n) {
    ramfs_copy(n->argv[0], n->argv[1], ramfs);
}

void find(ParsedCommand* n) {
    ramfs_find(n->argv[0], ramfs);
}

void getSectorData(ParsedCommand* n) {
    if (!is_ramfs) {
        bool ok;
        pfs_getSectorData(stringToUInt32(n->argv[0], &ok));
    } else {
        print("You're not in a persistent filesystem\n");
    }

    return;
}



void exist(ParsedCommand* n) {
    print(pfs->disk->exists ? "The disk exists" : "The disk does not exist");
    print("\n");
}

void printDiskData(ParsedCommand* n) {
    pfs_printData(pfs);
}




#ifndef _VGA_TEXT_MODE
bool next = true;

void change_screen_mode(ParsedCommand* n) {
    if (next) {
        default_bg_color = FB_BLACK;
        default_fg_color = FB_WHITE;
    } else {
        default_bg_color = FB_WHITE;
        default_fg_color = FB_BLACK;
    }
    next = !next;
    clean_screen();
}

void draw_rectangle(ParsedCommand* n) {
    bool err = false;
    uint32_t x1 = stringToUInt32(n->argv[0], &err);
    uint32_t y1 = stringToUInt32(n->argv[1], &err);
    uint32_t x2 = stringToUInt32(n->argv[2], &err);
    uint32_t y2 = stringToUInt32(n->argv[3], &err);
    if (!err) {println("Failed to turn string data into an unsigned integer"); return;}

    drawRect(x1, y1, x2, y2, default_fg_color);
}

void color(ParsedCommand* n) {
    switch (n->argv[0][0])
    {
    case 'w':
        if (default_bg_color == FB_WHITE) default_bg_color = FB_BLACK;
        default_fg_color = FB_WHITE;
        break;
    case 'b':
        if (default_bg_color == FB_BLACK) default_bg_color = FB_WHITE;
        default_fg_color = FB_BLACK;
        break;
    case 'a':
        if (default_bg_color == FB_BLUE) default_bg_color = FB_WHITE;
        default_fg_color = FB_BLUE;
        break;
    case 'g':
        if (default_bg_color == FB_GREEN) default_bg_color = FB_BLACK;
        default_fg_color = FB_GREEN;
        break;
    case 'p':
        if (default_bg_color == FB_PURPLE || default_bg_color == FB_BLACK) default_bg_color = FB_WHITE;
        default_fg_color = FB_PURPLE;
        break;
    case 'y':
        if (default_bg_color == FB_YELLOW) default_bg_color = FB_BLACK;
        default_fg_color = FB_YELLOW;
        break;
    }
    switch (n->argv[0][1])
    {
    case 'w':
        if (default_fg_color == FB_WHITE) default_fg_color = FB_BLACK;
        default_bg_color = FB_WHITE;
        break;
    case 'b':
        if (default_fg_color == FB_BLACK) default_fg_color = FB_WHITE;
        default_bg_color = FB_BLACK;
        break;
    case 'a':
        if (default_fg_color == FB_BLUE) default_fg_color = FB_WHITE;
        default_bg_color = FB_BLUE;
        break;
    case 'g':
        if (default_fg_color == FB_GREEN) default_fg_color = FB_BLACK;
        default_bg_color = FB_GREEN;
        break;
    case 'p':
        if (default_fg_color == FB_PURPLE || default_fg_color == FB_BLACK) default_fg_color = FB_WHITE;
        default_bg_color = FB_PURPLE;
        break;
    case 'y':
        if (default_fg_color == FB_YELLOW) default_fg_color = FB_BLACK;
        default_bg_color = FB_YELLOW;
        break;
    }
    clean_screen();
}
#else
void draw_rectangle(ParsedCommand* n) {
    println("Framebuffer is disabled");
}

void change_screen_mode(ParsedCommand* n) {
    println("Framebuffer is disabled");
}
#endif

const CMD commands[] = {
    { help, "help", "Show this message"},
    { man, "man", "See only the help message for a command. Args: man <cmd>"},
    { version, "version", "See the OS's version" },
    { clear, "clear", "Clear the screen"},
    { echo, "echo", "Write something on the terminal. Use: echo <message>" },
    { list, "ls", "Print the files that exist in this folder" },
    { makedir, "mkdir", "Create a folder with <arg> name"},
    { changedir, "cd", "Move through the filesystem" },
    { yourpath, "pwd", "Print your location in the filesystem" },
    { createFile, "touch", "Create a file" },
    { write, "write", "Write somthing onto a file. \nArgs: write <filename> <text content> <override (true or nothing)>"},
    { read, "cat", "Read a file. Args: cat <filename>"},
    { remove, "rm", "Remove a file. \nArgs: rm <filename/dirname> <r (to remove recursively a folder)>"},
    { removeDir, "rmdir", "Remove a directory. (Doesn't work if it's not empty)"},
    { move, "ren", "Rename a file/directory. Args: move <origin> <destiny>"},
    { copy, "copy", "Copy a file/directory. Args: copy <origin> <destiny>"},
    { size, "size", "Print the size of a file. Args: size <filename>"},
    { type, "type", "Print if <arg> is a folder or a file" },
    { mem, "mem", "Gives data about the allocated memory" },
    { find, "find", "Look for a file/folder. Args: find <file/folder>"},
    { get_millis, "millis", "Shows the time variable."},
    { get_seconds, "seconds", "Shows the time variable but in seconds."},
    { exist, "exists", "Says if the ATA device exists or not"},
    { format, "format", "Formats the device to get a PFS ready"},
    { mount, "mount", "Mount the ATA device" },
    { umount, "umount", "Go back to RamFS"},
    { printDiskData, "ddata", "Data about the disk"},
    { getSectorData, "sdata", "Get data about an specific sector. Args: sdata <sector id>"},
    { change_screen_mode, "smode", "Change the screen mode. Alter between light and dark"},
    { draw_rectangle, "drect", "Draw rectangle. Args (All are numbers): <x1> <y1> <x2> <y2>"},
    { color, "color", "Change the color of your shell"}
};

const size_t CMDS =
    sizeof(commands) / sizeof(commands[0]);