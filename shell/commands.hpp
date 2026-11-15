#pragma once
#include <drivers/vga/vga.hpp>
#include <stddef.hpp>
#include <fs/ramfs.hpp>
#include <timer/timer.hpp>
#include <fs/pfs.hpp>
#include <string.hpp>
#define MAX_ARGS 15
#define MAX_ARG_LENGTH 64
#define MAX_ARGS_LENGTH 224
#define MAX_CMD_LENGTH 32
using namespace VIDEO;
struct ParsedCommand {
    char cmd[MAX_CMD_LENGTH];
    char args[MAX_ARGS_LENGTH];
    char argv[MAX_ARGS][MAX_ARG_LENGTH];
    int argc;
    void tokenize();
};

typedef void (*func)(ParsedCommand&);
ParsedCommand cmd_cutter(const char* command);
struct CMD {
    func functionality;
    const char* name;
    const char* description;
};

inline bool is_ramfs;

// Remember, the pointers AFTER the functions
void help(ParsedCommand&);
void man(ParsedCommand&);
void echo(ParsedCommand&);
void mem(ParsedCommand&);
inline void version(ParsedCommand&) {
    print("PerseOS v0.2");
    print("\n");
}
inline void clear(ParsedCommand&) {
    clean_screen();
}

inline void list(ParsedCommand& n) {
    if (is_ramfs) {
        ramfs.ls(n.argv[0]);
    } else {
        persistent_filesystem.ls(n.argv[0]);
    }
}

inline void format(ParsedCommand& n) {
    persistent_filesystem.format();
}

inline void mount(ParsedCommand& n) {
    persistent_filesystem.mount();
    is_ramfs = false;
}

inline void umount(ParsedCommand& n) {
    is_ramfs = true;
}

inline void makedir(ParsedCommand& n) {
    if (is_ramfs) {
        ramfs.mkdir(n.argv[0]);
    } else {
        persistent_filesystem.mdir(n.argv[0], ReadWrite);
    }
}

inline void changedir(ParsedCommand& n) {
    if (is_ramfs) {
        ramfs.cd(n.argv[0]);
    } else {
        persistent_filesystem.cd(n.argv[0]);
    }
}

inline void yourpath(ParsedCommand&) {
    ramfs.pwd();
}

inline void createFile(ParsedCommand& n) {
    ramfs.create(n.argv[0]);
}

inline void type(ParsedCommand& n) {
    ramfs.gettype(n.argv[0]);
}

inline void write(ParsedCommand& n) {
    bool _override = false;
    if (streq(n.argv[2], "true")) _override = true;
    ramfs.write(n.argv[0], n.argv[1], _override);
}

inline void read(ParsedCommand& n) {
    ramfs.read(n.argv[0]);
}

inline void size(ParsedCommand& n) {
    ramfs.size(n.argv[0]);
}

inline void remove(ParsedCommand& n) {
    bool recursive = streq(n.argv[1], "r");
    ramfs.rm(n.argv[0], recursive);
}

inline void removeDir(ParsedCommand& n) {
    ramfs.rmdir(n.argv[0]);
}

inline void move(ParsedCommand& n) {
    ramfs.rename(n.argv[0], n.argv[1]);
}

inline void copy(ParsedCommand& n) {
    ramfs.copy(n.argv[0], n.argv[1]);
}

inline void find(ParsedCommand& n) {
    ramfs.find(n.argv[0]);
}

inline void getSectorData(ParsedCommand& n) {
    if (!is_ramfs) {
        bool ok;
        persistent_filesystem.getSectorData(stringToUInt32(n.argv[0], &ok));
    } else {
        print("You're not in a persistent filesystem\n");
    }

    return;
}

inline void millis(ParsedCommand& n) {
    print(intToString(Time::getGlobalTimer()));
    print("\n");
}

inline void seconds(ParsedCommand& n) {
    print(intToString(Time::seconds()));
    print("\n");
}

inline void exists(ParsedCommand& n) {
    print(persistent_filesystem.disk_exists() ? "The disk exists" : "The disk does not exist");
    print("\n");
}

inline void printDiskData(ParsedCommand& n) {
    persistent_filesystem.printData();
}

inline CMD commands[] = {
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
    { millis, "millis", "Shows the time variable."},
    { seconds, "seconds", "Shows the time variable but in seconds."},
    { exists, "exists", "Says if the ATA device exists or not"},
    { format, "format", "Formats the device to get a PFS ready"},
    { mount, "mount", "Mount the ATA device" },
    { umount, "umount", "Go back to RamFS"},
    { printDiskData, "ddata", "Data about the disk"},
    { getSectorData, "sdata", "Get data about an specific sector. Args: sdata <sector id>"}
};

constexpr size_t CMDS =
    sizeof(commands) / sizeof(commands[0]);