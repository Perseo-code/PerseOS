#pragma once
#include <drivers/vga/vga.h>
#include <stddef.h>
//#include <fs/ramfs.h>
#include <timer/timer.h>
//#include <fs/pfs.h>
#include <string.h>
#define MAX_ARGS 15
#define MAX_ARG_LENGTH 64
#define MAX_ARGS_LENGTH 224
#define MAX_CMD_LENGTH 32
typedef struct ParsedCommand {
    char cmd[MAX_CMD_LENGTH];
    char args[MAX_ARGS_LENGTH];
    char argv[MAX_ARGS][MAX_ARG_LENGTH];
    int argc;
} ParsedCommand;

void tokenize(ParsedCommand* pcmd);

typedef void (*func)(ParsedCommand*);
ParsedCommand cmd_cutter(const char* command);
typedef struct CMD {
    func functionality;
    const char* name;
    const char* description;
} CMD;

// bool is_ramfs;

// Remember, the pointers AFTER the functions
void help(ParsedCommand* n);
void man(ParsedCommand* n);
void echo(ParsedCommand* n);
void mem(ParsedCommand* n);


/*inline void list(ParsedCommand& n) {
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
*/

/*
inline void exists(ParsedCommand& n) {
    print(persistent_filesystem.disk_exists() ? "The disk exists" : "The disk does not exist");
    print("\n");
}

inline void printDiskData(ParsedCommand& n) {
    persistent_filesystem.printData();
}
*/
extern const CMD commands[];

extern const size_t CMDS;