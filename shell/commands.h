#pragma once
#include <drivers/vga/vga.h>
#include <stddef.h>
#include <fs/ramfs.h>
#include <timer/timer.h>
#include <fs/pfs.h>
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

extern struct RamFS* ramfs;
extern struct PFS* pfs;
extern const CMD commands[];

extern const size_t CMDS;