#pragma once
#include <drivers/keyboard/keyboard.h>
#include "commands.hpp"

void shell_init();
void shell_input();
void shell_execute();