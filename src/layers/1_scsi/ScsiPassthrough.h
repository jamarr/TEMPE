#pragma once

// ScsiPassthrough.h
// Low-level Windows SCSI passthrough via DeviceIoControl.
// Wraps IOCTL_SCSI_PASS_THROUGH_DIRECT for use in a JUCE plugin or standalone app.
//
// Usage:
//   ScsiPassthrough scsi;
//   if (scsi.open("\\\\.\\PhysicalDrive1")) {
//       std::vector<uint8_t> inqData;
//       auto result = scsi.inquiry(inqData);
//   }

#ifdef _WIN32
  #ifndef NOMINMAX
    #define NOMINMAX       // Prevent <windows.h> from defining min/max macros
  #endif
  #include <windows.h>
  #include <ntddscsi.h>    // SCSI_PASS_THROUGH_DIRECT, IOCTL_SCSI_PASS_THROUGH_DIRECT
  #include <winioctl.h>
#endif

#include <cstdint>
#include <string>
#include <vector>

// Constants

static constexpr size_t   SCSI_MAX_CDB_LENGTH    = 16;
static constexpr size_t   SCSI_SENSE_BUFFER_SIZE  = 32;
static constexpr uint32_t SCSI_SECTOR_SIZE        = 512;   // Standard SCSI-2 sector

// Transfer direction

enum class ScsiDirection {
    None,   // No data phase  (TEST UNIT READY, etc.)
    Read,   // Device -> Host  (INQUIRY, READ, etc.)
    Write,  // Host -> Device  (WRITE, etc.)
};

// Result

struct ScsiResult {
    bool        success         = false;
    uint8_t     scsiStatus      = 0;    // Raw SCSI status byte
    uint8_t     senseKey        = 0;    // Sense key (bits 3:0 of sense byte 2)
    uint8_t     asc             = 0;    // Additional Sense Code
    uint8_t     ascq            = 0;    // Additional Sense Code Qualifier
    uint8_t     senseBuffer[SCSI_SENSE_BUFFER_SIZE] = {};
    std::string errorMessage;
};

// ScsiPassthrough

class ScsiPassthrough {
public:
    ScsiPassthrough();
    ~ScsiPassthrough();

    // Non-copyable -- owns a HANDLE
    ScsiPassthrough(const ScsiPassthrough&)            = delete;
    ScsiPassthrough& operator=(const ScsiPassthrough&) = delete;

    // Device lifecycle

    // Open a physical drive path, e.g. "\\\\.\\PhysicalDrive1"
    // Requires elevated privileges (run as Administrator).
    bool        open(const std::string& devicePath);
    void        close();
    bool        isOpen() const;

    std::string getDevicePath() const { return m_devicePath; }

    // Raw command execution

    // Execute any SCSI command described by a CDB.
    // cdb          - Command Descriptor Block bytes
    // cdbLength    - Length of CDB (6, 10, 12, or 16)
    // data         - Data buffer (read or write); may be nullptr if dataLength == 0
    // dataLength   - Byte count for data transfer
    // direction    - Transfer direction
    // timeoutSecs  - SCSI command timeout
    ScsiResult  execute(
        const uint8_t*  cdb,
        uint8_t         cdbLength,
        void*           data,
        uint32_t        dataLength,
        ScsiDirection   direction,
        uint32_t        timeoutSecs = 10
    );

    // Convenience wrappers

    // INQUIRY (0x12) -- returns 96-byte standard inquiry data
    ScsiResult  inquiry(std::vector<uint8_t>& outData);

    // TEST UNIT READY (0x00) -- checks if device is ready
    ScsiResult  testUnitReady();

    // READ(10) (0x28) -- read 512-byte sectors
    // lba:            Logical Block Address (first sector)
    // transferBlocks: Number of 512-byte sectors to read
    ScsiResult  read10(uint32_t lba,
                       uint16_t transferBlocks,
                       std::vector<uint8_t>& outData);

    // WRITE(10) (0x2A) -- write 512-byte sectors
    ScsiResult  write10(uint32_t lba,
                        uint16_t transferBlocks,
                        const std::vector<uint8_t>& data);

    // Device enumeration

    // Enumerate accessible PhysicalDrive paths on this machine.
    // Returns paths like { "\\\\.\\PhysicalDrive0", "\\\\.\\PhysicalDrive1", ... }
    static std::vector<std::string> enumerateDevices();

private:
#ifdef _WIN32
    HANDLE      m_handle = INVALID_HANDLE_VALUE;
#endif
    std::string m_devicePath;
};
