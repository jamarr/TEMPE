#pragma once

// AkaiSamplerConnection.h
// High-level Akai S-series sampler interface.
//
// Sits on top of ScsiPassthrough and handles:
//   - Device discovery ("Find Sampler" flow from TEMPE)
//   - Akai S3000 filesystem parsing (partitions → volumes → files)
//   - Sample/program download and upload
//   - Live memory listing (vendor SCSI commands — requires hardware validation)
//
// Supports: S2000, S3000, S3000XL, S3200XL, CD3000XL (same filesystem format)
// Reference: https://lsnl.jp/~ohsaki/software/akaitools/S3000-format.html

#include "ScsiPassthrough.h"

#include <cstdint>
#include <string>
#include <vector>
#include <memory>
#include <functional>

// ── Filesystem constants ─────────────────────────────────────

static constexpr uint32_t AKAI_BLOCK_SIZE         = 0x2000;  // 8192 bytes
static constexpr uint32_t AKAI_SECTORS_PER_BLOCK  = 16;      // 16 × 512-byte sectors
static constexpr uint32_t AKAI_NAME_LENGTH         = 12;      // Bytes in an Akai-encoded name
static constexpr uint32_t AKAI_FILE_ENTRY_SIZE     = 24;      // Bytes per file entry
static constexpr uint32_t AKAI_VOLUME_ENTRY_SIZE   = 24;      // Bytes per volume entry
static constexpr uint32_t AKAI_FAT_ENTRY_FREE      = 0x0000;
static constexpr uint32_t AKAI_FAT_ENTRY_RESERVED  = 0x0040;
static constexpr uint32_t AKAI_FAT_ENTRY_EOF       = 0x00C0;

// Default SCSI IDs (as documented in the TEMPE manual)
static constexpr int AKAI_DEFAULT_SAMPLER_ID = 6;
static constexpr int AKAI_HOST_ADAPTER_ID    = 7;

// ── File types ───────────────────────────────────────────────

enum class AkaiFileType : uint8_t {
    Unknown      = 0x00,
    Drum         = 0x64,
    S1000Program = 0x70,
    S1000QL      = 0x71,
    S1000Sample  = 0x73,
    Effect       = 0x78,
    S3000Program = 0xF0,
    S3000Sample  = 0xF3,
};

static inline const char* akaiFileTypeName(AkaiFileType t) {
    switch (t) {
        case AkaiFileType::Drum:         return "Drum";
        case AkaiFileType::S1000Program: return "S1000 Program";
        case AkaiFileType::S1000Sample:  return "S1000 Sample";
        case AkaiFileType::Effect:       return "Effect";
        case AkaiFileType::S3000Program: return "S3000 Program";
        case AkaiFileType::S3000Sample:  return "S3000 Sample";
        default:                         return "Unknown";
    }
}

// ── Volume type ──────────────────────────────────────────────

enum class AkaiVolumeType : uint16_t {
    Inactive = 0,
    S1000    = 1,
    S3000    = 3,
};

// ── Data structures ──────────────────────────────────────────

struct AkaiFileEntry {
    std::string  name;
    AkaiFileType type        = AkaiFileType::Unknown;
    uint32_t     sizeBytes   = 0;
    uint16_t     startBlock  = 0;
};

struct AkaiVolume {
    std::string                 name;
    AkaiVolumeType              type       = AkaiVolumeType::Inactive;
    uint16_t                    startBlock = 0;
    std::vector<AkaiFileEntry>  files;
};

struct AkaiPartition {
    int                        index = 0;
    uint32_t                   startBlock = 0;
    std::vector<AkaiVolume>    volumes;
};

// Snapshot of what is currently loaded in the sampler's live RAM
struct AkaiMemoryItem {
    std::string  name;
    AkaiFileType type      = AkaiFileType::Unknown;
    bool         isActive  = false;   // Currently selected program / in-use sample
};

struct AkaiMemorySnapshot {
    std::vector<AkaiMemoryItem> programs;
    std::vector<AkaiMemoryItem> samples;
    uint32_t    freeMemoryBytes  = 0;
    uint32_t    totalMemoryBytes = 0;
    std::string currentProgramName;
};

// Information about a found Akai device
struct AkaiDeviceInfo {
    std::string devicePath;       // e.g. "\\\\.\\PhysicalDrive1"
    std::string vendorId;         // "AKAI"
    std::string productId;        // "S3000XL", "S2000", etc.
    std::string productRevision;  // Firmware revision string
    bool        isAkai   = false;
    bool        isReady  = false; // Responded to TEST UNIT READY
};

// ── AkaiSamplerConnection ────────────────────────────────────

class AkaiSamplerConnection {
public:

    // Callback types
    using ProgressCallback = std::function<void(float /*0..1*/, const std::string& /*status*/)>;
    using LogCallback      = std::function<void(const std::string& /*message*/)>;

    AkaiSamplerConnection();
    ~AkaiSamplerConnection();

    AkaiSamplerConnection(const AkaiSamplerConnection&)            = delete;
    AkaiSamplerConnection& operator=(const AkaiSamplerConnection&) = delete;

    // ── Discovery ────────────────────────────────────────────

    // Scan all SCSI devices for Akai samplers.
    // This is the "Find Sampler" flow from TEMPE.
    std::vector<AkaiDeviceInfo> findSamplers();

    // ── Connection management ────────────────────────────────

    bool            connect(const std::string& devicePath);
    void            disconnect();
    bool            isConnected() const;
    AkaiDeviceInfo  getDeviceInfo() const { return m_deviceInfo; }

    // ── Live sampler RAM ─────────────────────────────────────

    // Query what programs and samples are currently loaded in the sampler's RAM.
    // Uses Akai vendor-specific SCSI commands — must be validated against hardware.
    bool readMemorySnapshot(AkaiMemorySnapshot& outSnapshot);

    // ── Disk access (SCSI storage attached to the Akai) ──────

    // Read the full partition → volume → file tree from a SCSI device on the
    // Akai's bus (scsiId 0–5, or 0 for a drive directly attached to your PC
    // via the same Adaptec card).
    bool readPartitions(std::vector<AkaiPartition>& outPartitions,
                        ProgressCallback progress = nullptr);

    // Read the file listing for a specific volume
    bool readVolume(int partitionIndex,
                    int volumeIndex,
                    AkaiVolume& outVolume);

    // ── File transfer ─────────────────────────────────────────

    // Download raw bytes of a file from disk into outData
    bool downloadFile(const AkaiFileEntry&    file,
                      std::vector<uint8_t>&   outData,
                      ProgressCallback        progress = nullptr);

    // Upload a file to a volume (TODO: FAT allocation)
    bool uploadFile(int                        partitionIndex,
                    int                        volumeIndex,
                    const std::string&         name,
                    AkaiFileType               type,
                    const std::vector<uint8_t>& data,
                    ProgressCallback           progress = nullptr);

    // ── Akai name encoding ────────────────────────────────────

    // Convert 12-byte Akai-encoded name → ASCII string
    static std::string decodeAkaiName(const uint8_t* raw, size_t len = AKAI_NAME_LENGTH);

    // Convert ASCII string → 12-byte Akai-encoded name
    static void encodeAkaiName(const std::string& name,
                                uint8_t* outRaw, size_t len = AKAI_NAME_LENGTH);

    // ── Logging ───────────────────────────────────────────────
    void setLogCallback(LogCallback cb) { m_logCallback = cb; }

private:

    // ── Low-level block I/O ───────────────────────────────────

    // Read one Akai 8KB block (= 16 SCSI sectors)
    bool readAkaiBlock(uint32_t blockIndex, std::vector<uint8_t>& outBlock);

    // Write one Akai 8KB block
    bool writeAkaiBlock(uint32_t blockIndex, const std::vector<uint8_t>& block);

    // ── Filesystem parsing ────────────────────────────────────

    bool parseDiskInfoBlock(const std::vector<uint8_t>& block,
                             std::vector<uint32_t>& outPartitionStarts);

    bool parseVolumeEntry(const uint8_t* entry24, AkaiVolume& outVolume);

    bool parseFileEntry(const uint8_t* entry24, AkaiFileEntry& outFile);

    // Walk the FAT starting at fileStartBlock for fileSizeBytes
    bool buildBlockChain(uint32_t             volumeStartBlock,
                         uint16_t             fileStartBlock,
                         uint32_t             fileSizeBytes,
                         std::vector<uint32_t>& outChain);

    // ── Vendor SCSI commands (Akai-proprietary) ───────────────

    // Send an Akai vendor CDB and receive a response.
    // These command codes are partially reverse-engineered from TEMPE traces.
    bool sendVendorCommand(uint8_t                      vendorCommand,
                           const std::vector<uint8_t>&  params,
                           std::vector<uint8_t>&         outResponse,
                           uint32_t                      responseBufferSize = 256);

    // ── Helpers ───────────────────────────────────────────────

    void        log(const std::string& msg);
    bool        probeDevice(const std::string& path, AkaiDeviceInfo& outInfo);

    // ── State ─────────────────────────────────────────────────

    std::unique_ptr<ScsiPassthrough>  m_scsi;
    AkaiDeviceInfo                    m_deviceInfo;
    bool                              m_connected = false;
    LogCallback                       m_logCallback;
};
