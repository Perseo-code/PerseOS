#include <drivers/ATA/ATA.h>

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
    resetTimer();
    // We only break out when BUSY clears AND DATA REQUEST becomes active.
    asm volatile ("sti");
    uint8_t status;
    while (getTimer() < DEFAULT_ATA_TIMEOUT) {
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

bool init(struct ATA* disk) {
    outb(ATA_DRIVE_HEAD_SELECT, 0xA0);
    outb(ATA_SECTOR_COUNT, 0);
    outb(ATA_LBA_LOW, 0);
    outb(ATA_LBA_MID, 0);
    outb(ATA_LBA_HIGH, 0);
    
    outb(ATA_CMD_PORT, ATA_CMD_IDENTIFY);
    ataWait(); 
    disk->exists = false;
    uint8_t status = inb(ATA_CMD_PORT);
    if (status == 0) {
        disk->exists = false;
        RAISE(DeviceError, ERR_DEVICE_NOT_FOUND, false, "Couldn't find the ATA disk");
        return false; 
    }

    // Wait for drive to finish processing
    resetTimer();

    while (getTimer() < DEFAULT_ATA_TIMEOUT) {
        status = inb(ATA_CMD_PORT);
        if (!(status & ATA_SR_BSY)) {
            break;
        }
    }

    // Check if data is actually ready
    if (status & ATA_SR_BSY) {
        disk->exists = false;
        RAISE(DeviceError, ERR_TIMEOUT, false, "ATA Identify timed out");
        return false;
    }

    if (status & ATA_SR_DF) {
        disk->exists = false;
        RAISE(DeviceError, ERR_DEVICE_READ_FAILED, false, "ATA Device fault");
        return false;
    }

    if (status & ATA_SR_ERR) {
        disk->exists = false;
        RAISE(DeviceError, ERR_DEVICE_READ_FAILED, false, "Could not prepare ATA device");
        return false;
    }

    // DRQ must be set before reading the 512-byte IDENTIFY data
    if (!(status & ATA_SR_DRQ))
    {
        disk->exists = false;
        RAISE(DeviceError, ERR_DEVICE_READ_FAILED, false,
            "ATA IDENTIFY returned no data");
        return false;
    }

    // Read and CACHE the 512 bytes of drive info safely into the class
    for (int i = 0; i < 256; i++) {
        disk->identity_buf[i] = inw(ATA_DATA_PORT);
    }

    disk->exists = true;
    return true;
}

uint32_t getTotalSectors(struct ATA* disk) {
    if (!disk->exists) return 0;
    uint32_t sectors = disk->identity_buf[60] | ((uint32_t)(disk->identity_buf[61]) << 16); // The information can be found here
    return sectors;
}
void read28(uint32_t lba, uint8_t* buffer) {
    if (lba > 0x0FFFFFFF) {
        RAISE(DeviceError, ERR_DEVICE_READ_FAILED, false,
            "LBA exceeds ATA LBA28 range");
        return;
    }

    if (!exists) {
        RAISE(DeviceError, ERR_DEVICE_NOT_FOUND, false, "ATA Device Not Found");    
        return;
    }
    setLBAbits(lba);
    outb(ATA_CMD_PORT, ATA_CMD_READ); // READ SECTOR
    ATAResult wdrq = waitForDRQ();
    if (wdrq != ATA_OK) {
        //uint8_t err_reg = inb(ATA_ERRFEAT_PORT); // Read why it failed
        if (wdrq == ATA_ERR) RAISE(DeviceError, ERR_DEVICE_READ_FAILED, false, "Failed to read");
        else if (wdrq == ATA_DEV_FAULT) RAISE(DeviceError, ERR_DEVICE_READ_FAILED, false, "Device Faulted");
        else RAISE(DeviceError, ERR_TIMEOUT, false, "Device Timed out");
        return;
    }
    uint16_t* ptr = (uint16_t*)buffer;
    for (int i = 0; i < 256; i++) {
        ptr[i] = inw(ATA_DATA_PORT); // Data port
    }
}

void write28(uint32_t lba, const uint8_t* buffer) {
    print("Write process requested\n");
    if (lba > 0x0FFFFFFF) {
        RAISE(DeviceError, ERR_DEVICE_WRITE_FAILED, false,
            "LBA exceeds ATA LBA28 range");
        return;
    }
    print("Checking wether the device exists...");
    if (!exists) {
        RAISE(DeviceError, ERR_DEVICE_NOT_FOUND, false, "ATA Device Not found");
        return;
    }
    setLBAbits(lba);
    outb(ATA_CMD_PORT, ATA_CMD_WRITE);
    ATAResult n = waitForDRQ();
    if (n != ATA_OK) {
        // uint8_t err_reg = inb(ATA_ERRFEAT_PORT); // Read why it failed
        if (n == ATA_ERR)
            RAISE(DeviceError, ERR_DEVICE_WRITE_FAILED, false,
                "Device Write Failed");
        else if (n == ATA_DEV_FAULT)
            RAISE(DeviceError, ERR_DEVICE_WRITE_FAILED, false,
                "ATA Device Fault");
        else if (n == ATA_TIMEOUT)
            RAISE(DeviceError, ERR_TIMEOUT, false,
                "ATA Drive Timed Out");
        return;
    }

    const uint16_t* ptr = (uint16_t*)buffer;
    for (int i = 0; i < 256; i++) {
        outw(ATA_DATA_PORT, ptr[i]);
    }
    cacheFlush(); // CACHE FLUSH
}