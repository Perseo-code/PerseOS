#include "commands.h"
#include <string.h>
#include <error/error.h>
#include <stddef.h>
void tokenize(ParsedCommand* pcmd) {
    pcmd->argc = 0;
    int i = 0;
    bool inQuotes = false;
    while (pcmd->args[i] != '\0') {
        while (pcmd->args[i] == ' ') i++;
        if (pcmd->args[i] == '\0') return;

        int j = 0;
        while ((pcmd->args[i] != '\0'))
        {
            if (pcmd->args[i] == '"') {
                inQuotes = !inQuotes;
                i++;

                if (inQuotes) {
                    continue;
                }
                else {
                    break;
                }
            }
            if (pcmd->args[i] == ' ' && !inQuotes) {
                break;
            }
            if (j >= MAX_ARG_LENGTH - 1) {
                while (pcmd->args[i] != '\0') {
                    if (pcmd->args[i] == ' ' && !inQuotes) {
                        break;
                    }
                    else if (pcmd->args[i] == '"' && inQuotes) {
                        inQuotes = false;
                        i++;
                        break;
                    }
                    i++;
                }
            } else {
                pcmd->argv[pcmd->argc][j++] = pcmd->args[i++];
            }
        }
        
        if (inQuotes) {
            RAISE(SHELLERR, ERR_MISSING_QUOTE, true, NULL);
            inQuotes = false;
        }
        pcmd->argv[pcmd->argc][j] = '\0';
        pcmd->argc++;
    }
}

ParsedCommand cmd_cutter(const char* command){
    ParsedCommand result = {0};

    uint32_t i = 0;

    // Copy command name
    while (command[i] && command[i] != ' ')
    {
        result.cmd[i] = command[i];
        i++;
    }
    result.cmd[i] = '\0';

    // Skip spaces
    while (command[i] == ' ')
        i++;

    // Copy arguments
    uint32_t j = 0;
    while (command[i])
        result.args[j++] = command[i++];
    result.args[j] = '\0';
    tokenize(&result);
    return result;
}

void help(ParsedCommand* n) {  
    print("Commands: \n");
    for (int i = 0; i < CMDS; i++) {
        size_t command_name = strlen(commands[i].name) + 1;
        size_t command_desc = strlen(commands[i].description) + 1;
        size_t num_size = command_name + command_desc;
        char* num = (char*)kmalloc(num_size);
        memset(num, 32, num_size);
        strcpy(num, commands[i].name);
        join(num, " -> ", command_name - 1);
        size_t current = command_name + 4;
        join(num, commands[i].description, current);
        print(num);
        print("\n");
    }
}

void man(ParsedCommand* name) {
    bool found = false;
    int i = 0; 
    for (;i < CMDS; i++) {
        if (streq(commands[i].name, name->argv[0])) {
            found = true;
            break;
        }
    }

    if (!found) {
        print("The command ");
        print(name->argv[0]);
        print(" does not exist");
        return;
    }

    size_t command_name = strlen(commands[i].name) + 1;
    size_t command_desc = strlen(commands[i].description) + 1;
    size_t num_size = command_name + command_desc;
    char* num = (char*)kmalloc(num_size);
    memset(num, 32, num_size);
    strcpy(num, commands[i].name);
    join(num, " -> ", command_name - 1);
    size_t current = command_name + 4;
    join(num, commands[i].description, current);
    print(num);
    print("\n");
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