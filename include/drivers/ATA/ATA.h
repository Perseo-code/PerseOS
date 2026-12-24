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


#define SECTOR_SIZE 512

// Every port for ATA
#define ATA_DATA_PORT 0x1F0
#define ATA_ERRFEAT_PORT 0x1F1
#define ATA_SECTOR_COUNT 0x1F2
#define ATA_LBA_LOW 0x1F3
#define ATA_LBA_MID 0x1F4
#define ATA_LBA_HIGH 0x1F5
#define ATA_DRIVE_HEAD_SELECT 0x1F6
#define ATA_CMD_PORT 0x1F7
#define ATA_CTRL_PORT 0x3F6
// Commands
#define  ATA_CMD_READ        0x20
#define  ATA_CMD_WRITE       0x30
#define  ATA_CMD_IDENTIFY    0xEC
#define  ATA_CMD_CACHE_FLUSH 0xE7

// Status
#define ATA_SR_ERR 0x01
#define ATA_SR_DRQ 0x08
#define ATA_SR_DF 0x20
#define ATA_SR_BSY 0x80

struct ATA {
    uint16_t identity_buf[256];
    bool exists;
};


bool ata_init();
bool exists();
uint32_t getTotalSectors(struct ATA* disk);
void read28(uint32_t lba, uint8_t* buffer);
void write28(uint32_t lba, const uint8_t* buffer);