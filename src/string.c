#include <string.h>

#include <stdint.h>
#define MAX_U32 0xFFFFFFFF
// Convierte una cadena (decimal o hexadecimal "0x") a uint32_t.
// Devuelve true en 'ok' si el número es válido y no desborda los 32 bits.
uint32_t stringToUInt32(const char* str, bool* ok) {
    if (ok) *ok = false;
    if (str == NULL) return 0;

    // 1. Saltar espacios iniciales
    while (*str == ' ' || *str == '\t' || *str == '\n') {
        str++;
    }

    // 2. Rechazar números negativos o cadenas vacías
    if (*str == '\0' || *str == '-') return 0;
    if (*str == '+') str++;

    // 3. Detectar base 16 ("0x" o "0X") o base 10
    uint32_t base = 10;
    if (str[0] == '0' && (str[1] == 'x' || str[1] == 'X')) {
        base = 16;
        str += 2;
    }

    uint32_t result = 0;
    bool hasDigits = false;
    

    // 4. Convertir dígito a dígito comprobando overflow
    while (*str != '\0') {
        uint32_t digit = 0;

        if (*str >= '0' && *str <= '9') {
            digit = *str - '0';
        } else if (base == 16 && *str >= 'a' && *str <= 'f') {
            digit = *str - 'a' + 10;
        } else if (base == 16 && *str >= 'A' && *str <= 'F') {
            digit = *str - 'A' + 10;
        } else {
            break; // Carácter no válido
        }

        // Comprobar si result * base + digit superará 0xFFFFFFFF
        if (result > (MAX_U32 - digit) / base) {
            if (ok) *ok = false;
            return MAX_U32; // Overflow detectado
        }

        result = result * base + digit;
        hasDigits = true;
        str++;
    }

    if (ok) *ok = hasDigits;
    return result;
}




int32_t stringToInt(const char* str, bool* ok) {
    if (ok) *ok = false;
    if (str == NULL) return 0;

    // 1. Saltar espacios iniciales
    while (*str == ' ' || *str == '\t' || *str == '\n') {
        str++;
    }

    if (*str == '\0') return 0;

    // 2. Comprobar signo (+ o -)
    int32_t sign = 1;
    if (*str == '-') {
        sign = -1;
        str++;
    } else if (*str == '+') {
        str++;
    }

    // 3. Detectar si es hexadecimal ("0x" o "0X") o decimal (base 10)
    int base = 10;
    if (str[0] == '0' && (str[1] == 'x' || str[1] == 'X')) {
        base = 16;
        str += 2;
    }

    int32_t result = 0;
    bool hasDigits = false;

    // 4. Convertir dígito a dígito
    while (*str != '\0') {
        int digit = -1;

        if (*str >= '0' && *str <= '9') {
            digit = *str - '0';
        } else if (base == 16 && *str >= 'a' && *str <= 'f') {
            digit = *str - 'a' + 10;
        } else if (base == 16 && *str >= 'A' && *str <= 'F') {
            digit = *str - 'A' + 10;
        } else {
            break; // Se detiene si encuentra un carácter no numérico
        }

        result = result * base + digit;
        hasDigits = true;
        str++;
    }

    if (ok) *ok = hasDigits;
    return result * sign;
}



const char* intToString(int value)
{
    static char buffer[12];

    int i = 0;
    bool neg = false;

    if (value == 0)
    {
        buffer[0] = '0';
        buffer[1] = '\0';
        return buffer;
    }

    if (value < 0)
    {
        neg = true;
        value = -value;
    }

    while (value > 0)
    {
        buffer[i++] = '0' + value % 10;
        value /= 10;
    }

    if (neg)
        buffer[i++] = '-';

    buffer[i] = '\0';

    for (int j = 0; j < i / 2; j++)
    {
        char t = buffer[j];
        buffer[j] = buffer[i - j - 1];
        buffer[i - j - 1] = t;
    }

    return buffer;
}


const char* hexToString(uint32_t value)
{
    static char buffer[11]; // "0x" + 8 digits + '\0'

    const char* digits = "0123456789ABCDEF";

    buffer[0] = '0';
    buffer[1] = 'x';

    for (int i = 0; i < 8; i++)
    {
        buffer[9 - i] = digits[value & 0xF];
        value >>= 4;
    }

    buffer[10] = '\0';

    return buffer;
}

uint32_t strlen(const char* a) {
    uint32_t i = 0;
    while (a[i]) {
        i++;
    }

    return i;
}

char* strcpy(char* dest, const char* origin) {
    int i = 0;
    while (origin[i] != '\0') {
        dest[i] = origin[i];
        i++;
    }
    dest[i] = '\0';

    return dest;
}

void stradd(char* dest, const char* a, const char* b) {
    int i = 0;
    int j = 0;

    while (a[j] != '\0') {
        dest[i] = a[j];
        i++;
        j++;
    }

    j = 0; 

    while (b[j] != '\0') {
        dest[i] = b[j];
        i++;
        j++;
    }


    dest[i] = '\0';
}


bool streq(const char* a, const char* b)
{
    while (*a && *b)
    {
        if (*a != *b)
            return false;

        a++;
        b++;
    }

    return *a == *b;
}

void join(char* dest, const char* appended, size_t pos) {
    size_t appended_size = strlen(appended);
    size_t dest_size = strlen(dest) + 1;
    if (pos + appended_size > dest_size) return;
    for (size_t written = 0; written < appended_size; written++) {
        dest[pos + written] = appended[written];
    }
}


void* memset(void* dest, int val, unsigned long count) {
    unsigned char* ptr = (unsigned char*)dest;
    while (count-- > 0) {
        *ptr++ = (unsigned char)val;
    }
    return dest;
}

void* memcpy(void* dest, const void* src, size_t n) {
    uint8_t* d = (uint8_t*)dest;
    const uint8_t* s = (const uint8_t*)src;

    for (size_t i = 0; i < n; i++) {
        d[i] = s[i];
    }

    return dest;
}
