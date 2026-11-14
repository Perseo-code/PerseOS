#pragma once
#include <stdint.hpp>
#include <stddef.hpp>
class string {
private:
    char text[256];
    uint32_t length;
public:
    string(const char* str) {
        *this = str;
    }

    string() : length(0) { text[0] = '\0'; }

    /*string& operator=(const char* newValue) { 
            text = newValue;

            length = 0;
            while (newValue[length] != '\0')
                length++;

            return *this;
    }*/

    string& operator=(const char* str)
    {
        length = 0;

        while (str[length] && length < sizeof(text) - 1) // We create this operator so when you do string name = "something", the text is saved in the text variable
        {
            text[length] = str[length];
            length++;
        }

        text[length] = '\0';
        return *this;
    }
    
    uint32_t getSize() const {return length;};
    
    char get(uint32_t index) const {return text[index];}
    
    bool empty() {
        return length - 1;
    }

    string& join(const string& other)
    {
        uint32_t i = 0;

        while (length < sizeof(text) - 1 &&
            other.text[i] != '\0')
        {
            text[length++] = other.text[i++];
        }

        text[length] = '\0';
        return *this;
    }

    operator const char*() const {
            return text; // To make the text represent the variable
    };
    
};
const char* intToString(int value);
const char* hexToString(uint32_t value);
uint32_t stringToUInt32(const char* str, bool* ok);
int32_t stringToInt(const char* str, bool* ok);
bool streq(const char* a, const char* b);
char* strcpy(char* a, const char* b);
void stradd(char* dest, const char* a, const char* b);
uint32_t strlen(const char*);
extern "C" void* memset(void* dest, int val, unsigned long count);
extern "C" void* memcpy(void* dest, const void* src, size_t n);