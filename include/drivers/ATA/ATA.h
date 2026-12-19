#pragma once
#include <io/io.h>
#include <error/error.h>
#include <stdint.h>
#include <timer/timer.h>
#include <stdbool.h>
#define DEFAULT_ATA_TIMEOUT 3000
#define DEFAULT_ATA_RWAIT_TIME 5
typedef enum ATAResult {
    ATA_OK,
    ATA_TIMEOUT,
    ATA_ERR,
    ATA_DEV_FAULT // Yes, it's my fault. Get it?
} ATAResult;


const uint32_t SECTOR_SIZE = 512;

// Every port for ATA
const uint16_t ATA_DATA_PORT = 0x1F0;
const uint16_t ATA_ERRFEAT_PORT = 0x1F1;
const uint16_t ATA_SECTOR_COUNT = 0x1F2;
const uint16_t ATA_LBA_LOW = 0x1F3;
const uint16_t ATA_LBA_MID = 0x1F4;
const uint16_t ATA_LBA_HIGH = 0x1F5;
const uint16_t ATA_DRIVE_HEAD_SELECT = 0x1F6;
const uint16_t ATA_CMD_PORT = 0x1F7;
const uint16_t ATA_CTRL_PORT = 0x3F6;
// Commands
const uint8_t  ATA_CMD_READ        = 0x20;
const uint8_t  ATA_CMD_WRITE       = 0x30;
const uint8_t  ATA_CMD_IDENTIFY    = 0xEC;
const uint8_t  ATA_CMD_CACHE_FLUSH = 0xE7;

// Status
const uint8_t ATA_SR_ERR = 0x01;
const uint8_t ATA_SR_DRQ = 0x08;
const uint8_t ATA_SR_DF = 0x20;
const uint8_t ATA_SR_BSY = 0x80;

struct ATA {
    uint16_t identity_buf[256];
    bool exists;
};


bool ata_init();
bool exists();
uint32_t getTotalSectors();
void read28(uint32_t lba, uint8_t* buffer);
void write28(uint32_t lba, const uint8_t* buffer);