// AkaiSamplerConnection.cpp
// Akai S-series sampler interface — implementation.
//
// Filesystem format reference:
//   https://lsnl.jp/~ohsaki/software/akaitools/S3000-format.html
//
// Vendor command reference:
//   Partially reverse-engineered from TEMPE ASPI traces and the lakai project.
//   https://lakai.sourceforge.net/docs/s1000_sysex.html (MIDI SysEx reference,
//   some overlap with SCSI vendor commands)
//
// ── IMPORTANT: Vendor command offsets need live hardware validation ──────────
// The readMemorySnapshot() vendor commands are stubs based on community
// reverse engineering. Trace actual TEMPE traffic with a SCSI bus analyser
// (or Wireshark + USBPcap if using a USB-SCSI bridge) before shipping.

#include "AkaiSamplerConnection.h"

#include <cstring>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <stdexcept>

// ── Akai character encoding table ────────────────────────────
//
// The Akai S-series stores names as 12-byte sequences where each byte
// is a 6-bit code indexing into this 64-character table.
// Codes 0x00–0x3F map to: space ! " # $ % & ' ( ) * + , - . /
//                          0–9 : ; < = > ? @  A–Z  [ \ ] ^ _

static constexpr char AKAI_CHARS[64] = {
    ' ', '!', '"', '#', '$', '%', '&', '\'',
    '(', ')', '*', '+', ',', '-', '.', '/',
    '0', '1', '2', '3', '4', '5', '6', '7',
    '8', '9', ':', ';', '<', '=', '>', '?',
    '@', 'A', 'B', 'C', 'D', 'E', 'F', 'G',
    'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O',
    'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W',
    'X', 'Y', 'Z', '[', '\\',']', '^', '_'
};

static uint8_t asciiToAkaiCode(char c)
{
    c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    for (uint8_t i = 0; i < 64; i++) {
        if (AKAI_CHARS[i] == c) return i;
    }
    return 0; // default: space
}

// ── Constructor / Destructor ─────────────────────────────────

AkaiSamplerConnection::AkaiSamplerConnection()
    : m_scsi(std::make_unique<ScsiPassthrough>())
    , m_connected(false)
{
}

AkaiSamplerConnection::~AkaiSamplerConnection()
{
    disconnect();
}

// ── Name encoding ─────────────────────────────────────────────

std::string AkaiSamplerConnection::decodeAkaiName(const uint8_t* raw, size_t len)
{
    std::string result;
    result.reserve(len);

    for (size_t i = 0; i < len; i++) {
        uint8_t code = raw[i] & 0x3F;  // Only low 6 bits are valid
        result += AKAI_CHARS[code];     // code 0 = space, not null terminator
    }

    // Trim trailing spaces
    while (!result.empty() && result.back() == ' ')
        result.pop_back();

    return result;
}

void AkaiSamplerConnection::encodeAkaiName(const std::string& name,
                                            uint8_t* outRaw, size_t len)
{
    std::memset(outRaw, 0, len);
    for (size_t i = 0; i < name.size() && i < len; i++)
        outRaw[i] = asciiToAkaiCode(name[i]);
}

// ── Device probing ────────────────────────────────────────────

bool AkaiSamplerConnection::probeDevice(const std::string& path, AkaiDeviceInfo& outInfo)
{
    outInfo        = {};
    outInfo.devicePath = path;

    ScsiPassthrough probe;
    if (!probe.open(path)) return false;

    std::vector<uint8_t> inqData;
    auto result = probe.inquiry(inqData);
    if (!result.success || inqData.size() < 36) return false;

    // INQUIRY response layout (SPC-4):
    //   Byte 0:      Peripheral device type
    //   Bytes 8-15:  Vendor ID  (8 chars, space-padded)
    //   Bytes 16-31: Product ID (16 chars, space-padded)
    //   Bytes 32-35: Product revision (4 chars)

    auto trimRight = [](const std::string& s) {
        size_t end = s.find_last_not_of(' ');
        return (end == std::string::npos) ? "" : s.substr(0, end + 1);
    };

    outInfo.vendorId        = trimRight(std::string(reinterpret_cast<char*>(inqData.data() + 8),  8));
    outInfo.productId       = trimRight(std::string(reinterpret_cast<char*>(inqData.data() + 16), 16));
    outInfo.productRevision = trimRight(std::string(reinterpret_cast<char*>(inqData.data() + 32), 4));

    // Akai samplers report vendor "AKAI" (some versions: "AKAI   " with spaces)
    outInfo.isAkai = (outInfo.vendorId.rfind("AKAI", 0) == 0);

    if (outInfo.isAkai) {
        auto readyResult = probe.testUnitReady();
        outInfo.isReady  = readyResult.success;
    }

    return true;
}

// ── Discovery: findSamplers ───────────────────────────────────

std::vector<AkaiDeviceInfo> AkaiSamplerConnection::findSamplers()
{
    std::vector<AkaiDeviceInfo> found;

    log("[FindSampler] Scanning physical drives...");

    for (const auto& path : ScsiPassthrough::enumerateDevices()) {
        log("[FindSampler] Probing " + path);

        AkaiDeviceInfo info;
        if (!probeDevice(path, info)) {
            log("[FindSampler]   Could not open or inquire device");
            continue;
        }

        log("[FindSampler]   Vendor='" + info.vendorId
            + "' Product='" + info.productId + "'");

        if (info.isAkai) {
            std::string status = info.isReady ? "READY" : "NOT READY";
            log("[FindSampler]   *** Akai sampler found! " + status + " ***");
            found.push_back(info);
        }
    }

    if (found.empty())
        log("[FindSampler] No Akai samplers found. Check SCSI connections and power-on order.");

    return found;
}

// ── Connection ────────────────────────────────────────────────

bool AkaiSamplerConnection::connect(const std::string& devicePath)
{
    disconnect();
    log("[Connect] Connecting to " + devicePath + " ...");

    AkaiDeviceInfo info;
    if (!probeDevice(devicePath, info)) {
        log("[Connect] Failed to probe device");
        return false;
    }

    if (!info.isAkai) {
        log("[Connect] Not an Akai device (vendor='" + info.vendorId + "')");
        return false;
    }

    if (!info.isReady) {
        // Device may still be booting — caller can retry after a delay
        log("[Connect] WARNING: sampler reports NOT READY. Is it fully booted?");
        // We do not abort — some operations may still succeed
    }

    if (!m_scsi->open(devicePath)) {
        log("[Connect] Failed to open device handle (run as Administrator?)");
        return false;
    }

    m_deviceInfo = info;
    m_connected  = true;

    log("[Connect] Connected to " + info.productId
        + " (rev " + info.productRevision + ")");

    return true;
}

void AkaiSamplerConnection::disconnect()
{
    if (m_connected) {
        m_scsi->close();
        m_connected = false;
        m_deviceInfo = {};
        log("[Connect] Disconnected");
    }
}

bool AkaiSamplerConnection::isConnected() const
{
    return m_connected && m_scsi->isOpen();
}

// ── Block I/O ─────────────────────────────────────────────────
//
// One Akai "block" = 8192 bytes = 16 standard 512-byte SCSI sectors.
//
//   Akai block index 0   → SCSI LBA 0   (sectors 0–15)
//   Akai block index 1   → SCSI LBA 16  (sectors 16–31)
//   Akai block index N   → SCSI LBA N*16

bool AkaiSamplerConnection::readAkaiBlock(uint32_t blockIndex,
                                           std::vector<uint8_t>& outBlock)
{
    uint32_t lba = blockIndex * AKAI_SECTORS_PER_BLOCK;
    auto result  = m_scsi->read10(lba, static_cast<uint16_t>(AKAI_SECTORS_PER_BLOCK), outBlock);

    if (!result.success) {
        log("[BlockIO] Read failed at block " + std::to_string(blockIndex)
            + " (LBA " + std::to_string(lba) + "): " + result.errorMessage);
        return false;
    }

    return true;
}

bool AkaiSamplerConnection::writeAkaiBlock(uint32_t blockIndex,
                                            const std::vector<uint8_t>& block)
{
    if (block.size() != AKAI_BLOCK_SIZE) {
        log("[BlockIO] Write: buffer size mismatch (got "
            + std::to_string(block.size()) + ", expected "
            + std::to_string(AKAI_BLOCK_SIZE) + ")");
        return false;
    }

    uint32_t lba = blockIndex * AKAI_SECTORS_PER_BLOCK;
    auto result  = m_scsi->write10(lba, static_cast<uint16_t>(AKAI_SECTORS_PER_BLOCK), block);

    if (!result.success) {
        log("[BlockIO] Write failed at block " + std::to_string(blockIndex)
            + ": " + result.errorMessage);
        return false;
    }

    return true;
}

// ── Filesystem parsing ────────────────────────────────────────
//
// S3000 disk layout (from reverse engineering):
//
//   Block 0: Disk info
//     Offset 0x00–0x03: Header / magic bytes
//     Offset 0x04–0x05: Number of partitions (little-endian uint16)
//     Offset 0x06–0x07: Total blocks on disk
//     Offset 0x08+    : Partition start block table (2 bytes each, LE)
//
//   Each partition block contains volume entries (24 bytes each).
//   Each volume block contains file entries (24 bytes each).
//   A separate FAT table (located within the volume) links blocks for
//   multi-block files.

bool AkaiSamplerConnection::parseDiskInfoBlock(const std::vector<uint8_t>& block,
                                                std::vector<uint32_t>& outStarts)
{
    outStarts.clear();

    if (block.size() < AKAI_BLOCK_SIZE) {
        log("[FS] Disk info block too small");
        return false;
    }

    // Bytes 0x04-0x05: number of partitions
    uint16_t numParts = static_cast<uint16_t>(block[4] | (block[5] << 8));

    if (numParts == 0 || numParts > 8) {
        // Malformed or unformatted disk — scan for non-zero entries
        log("[FS] Unexpected partition count " + std::to_string(numParts)
            + ", scanning heuristically...");

        for (int i = 0; i < 8; i++) {
            size_t   off   = 8 + i * 2;
            uint16_t start = static_cast<uint16_t>(block[off] | (block[off + 1] << 8));
            if (start != 0x0000 && start != 0xFFFF)
                outStarts.push_back(start);
        }

        return !outStarts.empty();
    }

    for (uint16_t i = 0; i < numParts; i++) {
        size_t   off   = 8 + i * 2;
        uint16_t start = static_cast<uint16_t>(block[off] | (block[off + 1] << 8));
        outStarts.push_back(start);
    }

    return true;
}

bool AkaiSamplerConnection::parseVolumeEntry(const uint8_t* e, AkaiVolume& v)
{
    // Volume entry (24 bytes):
    //   [0x00-0x0B] name        (12 bytes, Akai-encoded)
    //   [0x0C-0x0D] volumeType  (uint16 LE: 0=inactive, 1=S1000, 3=S3000)
    //   [0x0E-0x0F] startBlock  (uint16 LE)
    //   [0x10-0x17] reserved

    v.name       = decodeAkaiName(e, AKAI_NAME_LENGTH);
    v.type       = static_cast<AkaiVolumeType>(e[0x0C] | (e[0x0D] << 8));
    v.startBlock = static_cast<uint16_t>(e[0x0E] | (e[0x0F] << 8));
    v.files.clear();

    return (v.type != AkaiVolumeType::Inactive) && (v.startBlock != 0);
}

bool AkaiSamplerConnection::parseFileEntry(const uint8_t* e, AkaiFileEntry& f)
{
    // File entry (24 bytes):
    //   [0x00-0x0B] name       (12 bytes, Akai-encoded)
    //   [0x0C-0x0F] unknown / padding
    //   [0x10]      fileType   (AkaiFileType enum)
    //   [0x11-0x13] sizeBytes  (24-bit LE)
    //   [0x14-0x15] startBlock (uint16 LE)
    //   [0x16-0x17] unknown

    f.name       = decodeAkaiName(e, AKAI_NAME_LENGTH);
    f.type       = static_cast<AkaiFileType>(e[0x10]);
    f.sizeBytes  = static_cast<uint32_t>(e[0x11] | (e[0x12] << 8) | (e[0x13] << 16));
    f.startBlock = static_cast<uint16_t>(e[0x14] | (e[0x15] << 8));

    if (f.name.empty() || f.sizeBytes == 0)
        return false;

    switch (f.type) {
        case AkaiFileType::Drum:
        case AkaiFileType::S1000Program:
        case AkaiFileType::S1000Sample:
        case AkaiFileType::Effect:
        case AkaiFileType::S3000Program:
        case AkaiFileType::S3000Sample:
            return true;
        default:
            return false;
    }
}

// ── FAT chain walking ─────────────────────────────────────────
//
// The Akai FAT occupies the first sectors of a volume's start block.
// Each FAT entry is 2 bytes (LE), indexed by block number:
//   0x0000 = free
//   0x0040 = reserved (e.g., the volume header block itself)
//   0x00C0 = end of file
//   other  = index of the next block in the chain
//
// The FAT for an 8KB block lives in the first 0x2000 bytes of the
// volume start block.  Max 341 entries per 8KB block (341 × 24 = 8184).

bool AkaiSamplerConnection::buildBlockChain(uint32_t             volumeStartBlock,
                                             uint16_t             fileStartBlock,
                                             uint32_t             fileSizeBytes,
                                             std::vector<uint32_t>& outChain)
{
    outChain.clear();

    // Read the FAT block (same block as volume start — the FAT spans first bytes)
    std::vector<uint8_t> fatBlock;
    if (!readAkaiBlock(volumeStartBlock, fatBlock))
        return false;

    uint32_t blocksNeeded = (fileSizeBytes + AKAI_BLOCK_SIZE - 1) / AKAI_BLOCK_SIZE;

    uint16_t current = fileStartBlock;
    uint32_t safetyCounter = 0;

    while (current != static_cast<uint16_t>(AKAI_FAT_ENTRY_EOF)
           && safetyCounter < blocksNeeded + 10)
    {
        outChain.push_back(current);
        ++safetyCounter;

        // FAT entry is 2 bytes at offset (current * 2) within the FAT block
        size_t offset = current * 2;
        if (offset + 1 >= fatBlock.size()) {
            log("[FAT] FAT index out of range at block " + std::to_string(current));
            break;
        }

        uint16_t next = static_cast<uint16_t>(fatBlock[offset] | (fatBlock[offset + 1] << 8));

        if (next == static_cast<uint16_t>(AKAI_FAT_ENTRY_FREE)) {
            log("[FAT] Unexpected free entry at block " + std::to_string(current));
            break;
        }

        current = next;

        if (current == static_cast<uint16_t>(AKAI_FAT_ENTRY_EOF))
            break;
    }

    return outChain.size() == blocksNeeded;
}

// ── readPartitions ────────────────────────────────────────────

bool AkaiSamplerConnection::readPartitions(std::vector<AkaiPartition>& outPartitions,
                                            ProgressCallback progress)
{
    if (!isConnected()) {
        log("[FS] Not connected");
        return false;
    }

    outPartitions.clear();

    // Step 1: Read disk info (block 0)
    log("[FS] Reading disk info block...");
    if (progress) progress(0.0f, "Reading disk info...");

    std::vector<uint8_t> diskBlock;
    if (!readAkaiBlock(0, diskBlock)) {
        log("[FS] Failed to read disk info block");
        return false;
    }

    // Step 2: Parse partition table
    std::vector<uint32_t> partStarts;
    if (!parseDiskInfoBlock(diskBlock, partStarts) || partStarts.empty()) {
        log("[FS] No valid partitions found. Is a formatted disk attached?");
        return false;
    }

    log("[FS] Found " + std::to_string(partStarts.size()) + " partition(s)");

    // Step 3: For each partition, read its volume directory
    for (size_t pi = 0; pi < partStarts.size(); pi++) {
        float pct = static_cast<float>(pi) / static_cast<float>(partStarts.size());
        if (progress) progress(pct, "Scanning partition " + std::to_string(pi + 1) + "...");

        AkaiPartition partition;
        partition.index      = static_cast<int>(pi);
        partition.startBlock = partStarts[pi];

        log("[FS]   Partition " + std::to_string(pi)
            + " @ block " + std::to_string(partition.startBlock));

        std::vector<uint8_t> partBlock;
        if (!readAkaiBlock(partition.startBlock, partBlock)) {
            log("[FS]   Could not read partition block, skipping");
            continue;
        }

        // S3000: volume entries fill the partition block, 24 bytes each
        // S3000 can have a second block of entries (up to 512 volumes total)
        size_t numEntries = AKAI_BLOCK_SIZE / AKAI_VOLUME_ENTRY_SIZE; // 341

        for (size_t vi = 0; vi < numEntries; vi++) {
            const uint8_t* entry = partBlock.data() + vi * AKAI_VOLUME_ENTRY_SIZE;
            AkaiVolume vol;
            if (parseVolumeEntry(entry, vol)) {
                log("[FS]     Volume '" + vol.name
                    + "' @ block " + std::to_string(vol.startBlock));
                partition.volumes.push_back(vol);
            }
        }

        outPartitions.push_back(partition);
    }

    if (progress) progress(1.0f, "Partition scan complete");
    return !outPartitions.empty();
}

// ── readVolume ────────────────────────────────────────────────

bool AkaiSamplerConnection::readVolume(int partitionIndex,
                                        int volumeIndex,
                                        AkaiVolume& outVolume)
{
    std::vector<AkaiPartition> partitions;
    if (!readPartitions(partitions))
        return false;

    if (partitionIndex < 0 || partitionIndex >= static_cast<int>(partitions.size())) {
        log("[FS] Partition index out of range: " + std::to_string(partitionIndex));
        return false;
    }

    auto& part = partitions[partitionIndex];

    if (volumeIndex < 0 || volumeIndex >= static_cast<int>(part.volumes.size())) {
        log("[FS] Volume index out of range: " + std::to_string(volumeIndex));
        return false;
    }

    outVolume = part.volumes[volumeIndex];

    // Read the volume's start block to get its file directory
    std::vector<uint8_t> volBlock;
    if (!readAkaiBlock(outVolume.startBlock, volBlock)) {
        log("[FS] Could not read volume block for '" + outVolume.name + "'");
        return false;
    }

    outVolume.files.clear();

    // File entries start at offset 0 within the volume block (after FAT area).
    // In S3000 format, file entries share space with the FAT.
    // The safe approach: parse from offset 0x40 (after the reserved FAT header).
    constexpr size_t FILE_ENTRY_OFFSET = 0x40;
    size_t numEntries = (AKAI_BLOCK_SIZE - FILE_ENTRY_OFFSET) / AKAI_FILE_ENTRY_SIZE;

    for (size_t i = 0; i < numEntries; i++) {
        size_t        off   = FILE_ENTRY_OFFSET + i * AKAI_FILE_ENTRY_SIZE;
        const uint8_t* entry = volBlock.data() + off;

        AkaiFileEntry file;
        if (parseFileEntry(entry, file)) {
            log("[FS]       " + std::string(akaiFileTypeName(file.type))
                + " '" + file.name + "' "
                + std::to_string(file.sizeBytes) + " bytes");
            outVolume.files.push_back(file);
        }
    }

    log("[FS]   Volume '" + outVolume.name + "': "
        + std::to_string(outVolume.files.size()) + " file(s)");

    return true;
}

// ── downloadFile ──────────────────────────────────────────────

bool AkaiSamplerConnection::downloadFile(const AkaiFileEntry&  file,
                                          std::vector<uint8_t>& outData,
                                          ProgressCallback      progress)
{
    if (!isConnected()) return false;

    outData.clear();
    outData.reserve(file.sizeBytes);

    uint32_t blocksNeeded = (file.sizeBytes + AKAI_BLOCK_SIZE - 1) / AKAI_BLOCK_SIZE;

    log("[Transfer] Downloading '" + file.name + "' ("
        + std::to_string(file.sizeBytes) + " bytes, "
        + std::to_string(blocksNeeded) + " block(s))");

    // NOTE: For correctness, build the FAT block chain here using buildBlockChain().
    // Contiguous fallback is used below until FAT walking is validated on hardware.
    // TODO: replace with buildBlockChain() once tested.

    for (uint32_t b = 0; b < blocksNeeded; b++) {
        float pct = static_cast<float>(b) / static_cast<float>(blocksNeeded);
        if (progress)
            progress(pct, "Reading block " + std::to_string(b + 1)
                     + "/" + std::to_string(blocksNeeded));

        std::vector<uint8_t> block;
        uint32_t blockAddr = file.startBlock + b; // contiguous assumption

        if (!readAkaiBlock(blockAddr, block)) {
            log("[Transfer] Read failed at block " + std::to_string(blockAddr));
            return false;
        }

        // On the final block, only append up to the remaining bytes
        size_t remaining = file.sizeBytes - outData.size();
        size_t toCopy    = std::min(remaining, static_cast<size_t>(AKAI_BLOCK_SIZE));

        outData.insert(outData.end(), block.begin(), block.begin() + toCopy);
    }

    if (progress) progress(1.0f, "Download complete");

    bool ok = (outData.size() == file.sizeBytes);
    if (ok)
        log("[Transfer] Done: " + std::to_string(outData.size()) + " bytes");
    else
        log("[Transfer] Size mismatch! Expected " + std::to_string(file.sizeBytes)
            + " got " + std::to_string(outData.size()));

    return ok;
}

// ── uploadFile ────────────────────────────────────────────────
// TODO: This requires FAT allocation logic (find free blocks, update FAT,
//       write file entry). Marked as stub until FAT write is implemented.

bool AkaiSamplerConnection::uploadFile(int                         /*partitionIndex*/,
                                        int                         /*volumeIndex*/,
                                        const std::string&           name,
                                        AkaiFileType                 /*type*/,
                                        const std::vector<uint8_t>& /*data*/,
                                        ProgressCallback             progress)
{
    log("[Transfer] uploadFile for '" + name + "': FAT allocation not yet implemented");
    if (progress) progress(0.0f, "Not implemented");
    return false;
}

// ── readMemorySnapshot ────────────────────────────────────────
//
// Reads what programs and samples are currently live in the sampler's RAM.
//
// The Akai S-series exposes RAM through proprietary SCSI vendor commands.
// The exact CDB layout here is based on community reverse engineering of
// TEMPE traffic (ASPI traces from the late 1990s) and is flagged as
// NEEDS HARDWARE VALIDATION.
//
// Alternative: use MIDI SysEx (Request List of Resident Program Names,
// function code RPLIST) if you have a MIDI connection alongside SCSI.
// See: https://lakai.sourceforge.net/docs/s1000_sysex.html

bool AkaiSamplerConnection::readMemorySnapshot(AkaiMemorySnapshot& outSnapshot)
{
    if (!isConnected()) return false;

    outSnapshot = {};
    log("[Memory] Requesting live RAM snapshot...");

    // ── Program list ──────────────────────────────────────────
    {
        // Vendor CDB: opcode 0xC0, sub-cmd 0x01 = list programs
        // *** NEEDS HARDWARE VALIDATION — offsets may be wrong ***
        std::vector<uint8_t> params = { 0x01 };
        std::vector<uint8_t> response;

        if (!sendVendorCommand(0xC0, params, response)) {
            log("[Memory] Vendor command for program list failed");
            log("[Memory] Hint: Try MIDI SysEx RPLIST as an alternative");
            return false;
        }

        // Expected response layout (unvalidated):
        //   Byte 0:     Number of programs (0–99)
        //   Bytes 1+:   12-byte Akai-encoded names, one per program
        if (!response.empty()) {
            uint8_t count = response[0];
            for (int i = 0; i < count; i++) {
                size_t nameOffset = 1 + static_cast<size_t>(i) * AKAI_NAME_LENGTH;
                if (nameOffset + AKAI_NAME_LENGTH > response.size()) break;

                AkaiMemoryItem item;
                item.name     = decodeAkaiName(response.data() + nameOffset);
                item.type     = AkaiFileType::S3000Program;
                item.isActive = (i == 0); // First program is typically active
                outSnapshot.programs.push_back(item);
            }
        }
    }

    // ── Sample list ───────────────────────────────────────────
    {
        // Vendor CDB: opcode 0xC0, sub-cmd 0x02 = list samples
        // *** NEEDS HARDWARE VALIDATION ***
        std::vector<uint8_t> params = { 0x02 };
        std::vector<uint8_t> response;

        if (!sendVendorCommand(0xC0, params, response)) {
            log("[Memory] Vendor command for sample list failed");
            return false;
        }

        if (!response.empty()) {
            uint8_t count = response[0];
            for (int i = 0; i < count; i++) {
                size_t nameOffset = 1 + static_cast<size_t>(i) * AKAI_NAME_LENGTH;
                if (nameOffset + AKAI_NAME_LENGTH > response.size()) break;

                AkaiMemoryItem item;
                item.name = decodeAkaiName(response.data() + nameOffset);
                item.type = AkaiFileType::S3000Sample;
                outSnapshot.samples.push_back(item);
            }
        }
    }

    log("[Memory] Snapshot: "
        + std::to_string(outSnapshot.programs.size()) + " program(s), "
        + std::to_string(outSnapshot.samples.size())  + " sample(s)");

    return true;
}

// ── sendVendorCommand ─────────────────────────────────────────

bool AkaiSamplerConnection::sendVendorCommand(uint8_t                      vendorOpcode,
                                               const std::vector<uint8_t>&  params,
                                               std::vector<uint8_t>&         outResponse,
                                               uint32_t                      responseBufSize)
{
    // Build a 10-byte vendor CDB
    uint8_t cdb[10] = {};
    cdb[0] = vendorOpcode;

    for (size_t i = 0; i < params.size() && i < 9; i++)
        cdb[1 + i] = params[i];

    outResponse.assign(responseBufSize, 0);

    auto result = m_scsi->execute(
        cdb, 10,
        outResponse.data(),
        responseBufSize,
        ScsiDirection::Read,
        10
    );

    if (!result.success) {
        std::ostringstream oss;
        oss << "[Vendor] Command 0x" << std::hex << static_cast<int>(vendorOpcode)
            << " failed: " << result.errorMessage;
        log(oss.str());
        return false;
    }

    return true;
}

// ── Logging ───────────────────────────────────────────────────

void AkaiSamplerConnection::log(const std::string& msg)
{
    if (m_logCallback)
        m_logCallback(msg);
}
