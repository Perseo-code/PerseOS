#include <drivers/ATA/ATA.hpp>

bool ATA::init() {
    outb(ATA_DRIVE_HEAD_SELECT, 0xA0);
    outb(ATA_SECTOR_COUNT, 0);
    outb(ATA_LBA_LOW, 0);
    outb(ATA_LBA_MID, 0);
    outb(ATA_LBA_HIGH, 0);
    
    outb(ATA_CMD_PORT, ATA_CMD_IDENTIFY);
    ataWait(); 

    uint8_t status = inb(ATA_CMD_PORT);
    if (status == 0) {
        device_found = false;
        RAISE(DeviceError, ERR_DEVICE_NOT_FOUND, false, "Couldn't find the ATA disk");
        return false; 
    }

    // Wait for drive to finish processing
    Time::resetTimer();

    while (Time::getTimer() < DEFAULT_ATA_TIMEOUT) {
        status = inb(ATA_CMD_PORT);
        if (!(status & ATA_SR_BSY)) {
            break;
        }
    }

    // Check if data is actually ready
    if (status & ATA_SR_BSY) {
        device_found = false;
        RAISE(DeviceError, ERR_TIMEOUT, false, "ATA Identify timed out");
        return false;
    }

    if (status & ATA_SR_DF) {
        device_found = false;
        RAISE(DeviceError, ERR_DEVICE_READ_FAILED, false, "ATA Device fault");
        return false;
    }

    if (status & ATA_SR_ERR) {
        device_found = false;
        RAISE(DeviceError, ERR_DEVICE_READ_FAILED, false, "Could not prepare ATA device");
        return false;
    }

    // DRQ must be set before reading the 512-byte IDENTIFY data
    if (!(status & ATA_SR_DRQ))
    {
        device_found = false;
        RAISE(DeviceError, ERR_DEVICE_READ_FAILED, false,
            "ATA IDENTIFY returned no data");
        return false;
    }

    // Read and CACHE the 512 bytes of drive info safely into the class
    for (int i = 0; i < 256; i++) {
        identity_buf[i] = inw(ATA_DATA_PORT);
    }

    device_found = true;
    return true;
}

bool ATA::exists() {
    return device_found;
}
uint32_t ATA::getTotalSectors() const {
    if (!device_found) return 0;
    uint32_t sectors = identity_buf[60] | ((uint32_t)(identity_buf[61]) << 16); // The information can be found here
    return sectors;
}
void ATA::read28(uint32_t lba, uint8_t* buffer) {
    if (lba > 0x0FFFFFFF) {
        RAISE(DeviceError, ERR_DEVICE_READ_FAILED, false,
            "LBA exceeds ATA LBA28 range");
        return;
    }

    if (!device_found) {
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

void ATA::write28(uint32_t lba, const uint8_t* buffer) {
    print("Write process requested\n");
    if (lba > 0x0FFFFFFF) {
        RAISE(DeviceError, ERR_DEVICE_WRITE_FAILED, false,
            "LBA exceeds ATA LBA28 range");
        return;
    }
    print("Checking wether the device exists...");
    if (!device_found) {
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