#pragma once
#include <io/io.hpp>
#include <error/error.hpp>
#include <stdint.hpp>
#include <timer/timer.hpp>
#define DEFAULT_ATA_TIMEOUT 3000
#define DEFAULT_ATA_RWAIT_TIME 5
enum ATAResult {
    ATA_OK,
    ATA_TIMEOUT,
    ATA_ERR,
    ATA_DEV_FAULT // Yes, it's my fault. Get it?
};


constexpr uint32_t SECTOR_SIZE = 512;

// Every port for ATA
constexpr uint16_t ATA_DATA_PORT = 0x1F0;
constexpr uint16_t ATA_ERRFEAT_PORT = 0x1F1;
constexpr uint16_t ATA_SECTOR_COUNT = 0x1F2;
constexpr uint16_t ATA_LBA_LOW = 0x1F3;
constexpr uint16_t ATA_LBA_MID = 0x1F4;
constexpr uint16_t ATA_LBA_HIGH = 0x1F5;
constexpr uint16_t ATA_DRIVE_HEAD_SELECT = 0x1F6;
constexpr uint16_t ATA_CMD_PORT = 0x1F7;
constexpr uint16_t ATA_CTRL_PORT = 0x3F6;
// Commands
constexpr uint8_t  ATA_CMD_READ        = 0x20;
constexpr uint8_t  ATA_CMD_WRITE       = 0x30;
constexpr uint8_t  ATA_CMD_IDENTIFY    = 0xEC;
constexpr uint8_t  ATA_CMD_CACHE_FLUSH = 0xE7;

// Status
constexpr uint8_t ATA_SR_ERR = 0x01;
constexpr uint8_t ATA_SR_DRQ = 0x08;
constexpr uint8_t ATA_SR_DF = 0x20;
constexpr uint8_t ATA_SR_BSY = 0x80;

class ATA {
private:
    uint16_t identity_buf[256];
    bool device_found = false;
    void cacheFlush() {
        outb(ATA_CMD_PORT, ATA_CMD_CACHE_FLUSH);
        ataWait();
        while (inb(ATA_CMD_PORT) & ATA_SR_BSY);
    }

    void setLBAbits(uint32_t lba) {
        while (inb(ATA_CMD_PORT) & ATA_SR_BSY);

        outb(ATA_DRIVE_HEAD_SELECT, (uint8_t)(0xE0 | ((lba >> 24) & 0x0F)));
        ataWait();
        outb(ATA_SECTOR_COUNT, 1);
        outb(ATA_LBA_LOW, (uint8_t)(lba & 0xFF));
        outb(ATA_LBA_MID, (uint8_t)((lba >> 8) & 0xFF));
        outb(ATA_LBA_HIGH, (uint8_t)((lba >> 16) & 0xFF));
    }

    void ataWait() { 
        inb(ATA_CTRL_PORT);
        inb(ATA_CTRL_PORT);
        inb(ATA_CTRL_PORT);
        inb(ATA_CTRL_PORT);
    }   

    ATAResult waitForDRQ() {
        ataWait();
        Time::resetTimer();
        // We only break out when BUSY clears AND DATA REQUEST becomes active.
        asm volatile ("sti");
        uint8_t status;
        while (Time::getTimer() < DEFAULT_ATA_TIMEOUT) {
            //print("Timer has fired = ");
            //print(intToString(irq0Count));
            //print(" times\n");  
            status = inb(ATA_CMD_PORT);
            //print("Started loop\n");
            if (!(status & ATA_SR_BSY) && (status & ATA_SR_DF)) {
                return ATA_DEV_FAULT;
            }

            if (!(status & ATA_SR_BSY) && (status & ATA_SR_ERR)) {
                return ATA_ERR;
            }

            if (!(status & ATA_SR_BSY) && (status & ATA_SR_DRQ)) {
                return ATA_OK;
            }
        }
        print(hexToString(status));
        return ATA_TIMEOUT; // Timeout!
    }
public:
    bool init();
    bool exists();
    uint32_t getTotalSectors() const;
    void read28(uint32_t lba, uint8_t* buffer);
    void write28(uint32_t lba, const uint8_t* buffer);
};