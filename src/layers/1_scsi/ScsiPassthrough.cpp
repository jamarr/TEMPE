// ScsiPassthrough.cpp
// Windows implementation of SCSI passthrough via IOCTL_SCSI_PASS_THROUGH_DIRECT.
//
// Build notes (JUCE / CMake):
//   - Link against setupapi.lib (for enumeration)
//   - Target Windows 10/11 x64 with the Adaptec 29320LPE driver installed.
//   - Run your host process as Administrator; SCSI IOCTLs require elevation.

#include "ScsiPassthrough.h"

#ifdef _WIN32

#include <setupapi.h>          // SetupDiGetClassDevs etc.
#include <devguid.h>           // GUID_DEVCLASS_DISKDRIVE
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cstring>

// ── Internal helper: SPTD wrapper ────────────────────────────
//
// SCSI_PASS_THROUGH_DIRECT requires the sense buffer to be contiguous
// in memory immediately after the structure itself.

#pragma pack(push, 1)
struct SptdWithSense {
    SCSI_PASS_THROUGH_DIRECT sptd;
    uint8_t                  senseBuf[SCSI_SENSE_BUFFER_SIZE];
};
#pragma pack(pop)

// ── Helpers ──────────────────────────────────────────────────

static std::string win32ErrorString(DWORD code)
{
    char buf[256] = {};
    FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                   nullptr, code, 0, buf, sizeof(buf), nullptr);
    // Trim trailing newline
    std::string s(buf);
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' '))
        s.pop_back();
    return s;
}

// ── Constructor / Destructor ─────────────────────────────────

ScsiPassthrough::ScsiPassthrough()
    : m_handle(INVALID_HANDLE_VALUE)
{
}

ScsiPassthrough::~ScsiPassthrough()
{
    close();
}

// ── open / close / isOpen ────────────────────────────────────

bool ScsiPassthrough::open(const std::string& devicePath)
{
    close();

    // FILE_FLAG_NO_BUFFERING is important for direct I/O to physical drives.
    // GENERIC_READ | GENERIC_WRITE is required for DeviceIoControl with SCSI pass-through.
    m_handle = CreateFileA(
        devicePath.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );

    if (m_handle == INVALID_HANDLE_VALUE) {
        // Common failure reason: not running as Administrator
        return false;
    }

    m_devicePath = devicePath;
    return true;
}

void ScsiPassthrough::close()
{
    if (m_handle != INVALID_HANDLE_VALUE) {
        CloseHandle(m_handle);
        m_handle = INVALID_HANDLE_VALUE;
        m_devicePath.clear();
    }
}

bool ScsiPassthrough::isOpen() const
{
    return m_handle != INVALID_HANDLE_VALUE;
}

// ── Core: execute ────────────────────────────────────────────

ScsiResult ScsiPassthrough::execute(
    const uint8_t*  cdb,
    uint8_t         cdbLength,
    void*           data,
    uint32_t        dataLength,
    ScsiDirection   direction,
    uint32_t        timeoutSecs)
{
    ScsiResult result = {};

    if (!isOpen()) {
        result.errorMessage = "Device is not open";
        return result;
    }

    if (cdbLength == 0 || cdbLength > SCSI_MAX_CDB_LENGTH) {
        result.errorMessage = "Invalid CDB length: " + std::to_string(cdbLength);
        return result;
    }

    if (dataLength > 0 && data == nullptr) {
        result.errorMessage = "dataLength > 0 but data pointer is null";
        return result;
    }

    // ── Build SCSI_PASS_THROUGH_DIRECT ────────────────────────

    SptdWithSense sw = {};
    auto& s = sw.sptd;

    s.Length             = sizeof(SCSI_PASS_THROUGH_DIRECT);
    s.ScsiStatus         = 0;
    s.PathId             = 0;
    s.TargetId           = 0;    // Overridden by the device path
    s.Lun                = 0;
    s.CdbLength          = cdbLength;
    s.SenseInfoLength    = SCSI_SENSE_BUFFER_SIZE;
    s.TimeOutValue       = timeoutSecs;

    // Sense buffer immediately follows the sptd struct
    s.SenseInfoOffset = offsetof(SptdWithSense, senseBuf);

    switch (direction) {
        case ScsiDirection::Read:
            s.DataIn = SCSI_IOCTL_DATA_IN;
            break;
        case ScsiDirection::Write:
            s.DataIn = SCSI_IOCTL_DATA_OUT;
            break;
        default:
            s.DataIn = SCSI_IOCTL_DATA_UNSPECIFIED;
            break;
    }

    s.DataTransferLength = dataLength;
    s.DataBuffer         = (dataLength > 0) ? data : nullptr;

    std::memset(s.Cdb, 0, sizeof(s.Cdb));
    std::memcpy(s.Cdb, cdb, cdbLength);

    // ── Issue IOCTL ───────────────────────────────────────────

    DWORD bytesReturned = 0;
    BOOL  ok = DeviceIoControl(
        m_handle,
        IOCTL_SCSI_PASS_THROUGH_DIRECT,
        &sw, sizeof(sw),
        &sw, sizeof(sw),
        &bytesReturned,
        nullptr
    );

    // Copy sense buffer regardless of outcome — useful for diagnostics
    std::memcpy(result.senseBuffer, sw.senseBuf, SCSI_SENSE_BUFFER_SIZE);

    if (!ok) {
        DWORD err = GetLastError();
        result.success      = false;
        result.errorMessage = "DeviceIoControl failed (0x"
                            + [&]{ std::ostringstream o; o << std::hex << err; return o.str(); }()
                            + "): " + win32ErrorString(err);
        return result;
    }

    // ── Check SCSI status ─────────────────────────────────────
    //
    // SCSI status 0x00 = GOOD; anything else is an error.
    // 0x02 = CHECK CONDITION (sense data is valid)
    // 0x08 = BUSY

    result.scsiStatus = s.ScsiStatus;

    if (s.ScsiStatus != 0x00) {
        result.success  = false;
        result.senseKey = result.senseBuffer[2] & 0x0F;   // Bits 3:0
        result.asc      = result.senseBuffer[12];
        result.ascq     = result.senseBuffer[13];

        std::ostringstream oss;
        oss << "SCSI check condition:"
            << " status=0x"   << std::hex << std::setw(2) << std::setfill('0') << (int)s.ScsiStatus
            << " senseKey=0x" << (int)result.senseKey
            << " ASC=0x"      << (int)result.asc
            << " ASCQ=0x"     << (int)result.ascq;
        result.errorMessage = oss.str();
        return result;
    }

    result.success = true;
    return result;
}

// ── Convenience: inquiry ─────────────────────────────────────

ScsiResult ScsiPassthrough::inquiry(std::vector<uint8_t>& outData)
{
    constexpr uint8_t ALLOC_LEN = 96;
    outData.assign(ALLOC_LEN, 0);

    // Standard INQUIRY CDB (6 bytes)
    // [0]=0x12  [1]=EVPD=0  [2]=PageCode=0  [3]=0  [4]=AllocLen  [5]=Control
    uint8_t cdb[6] = { 0x12, 0x00, 0x00, 0x00, ALLOC_LEN, 0x00 };

    return execute(cdb, 6, outData.data(), ALLOC_LEN, ScsiDirection::Read);
}

// ── Convenience: testUnitReady ───────────────────────────────

ScsiResult ScsiPassthrough::testUnitReady()
{
    // TEST UNIT READY: 6-byte CDB, all zeros, no data phase
    uint8_t cdb[6] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
    return execute(cdb, 6, nullptr, 0, ScsiDirection::None);
}

// ── Convenience: read10 ──────────────────────────────────────

ScsiResult ScsiPassthrough::read10(uint32_t lba,
                                    uint16_t transferBlocks,
                                    std::vector<uint8_t>& outData)
{
    uint32_t dataBytes = (uint32_t)transferBlocks * SCSI_SECTOR_SIZE;
    outData.assign(dataBytes, 0);

    // READ(10) CDB (10 bytes)
    // [0]=0x28  [1]=0  [2-5]=LBA(BE)  [6]=0  [7-8]=TransferLen(BE)  [9]=Control
    uint8_t cdb[10] = {
        0x28,
        0x00,
        static_cast<uint8_t>((lba >> 24) & 0xFF),
        static_cast<uint8_t>((lba >> 16) & 0xFF),
        static_cast<uint8_t>((lba >>  8) & 0xFF),
        static_cast<uint8_t>((lba >>  0) & 0xFF),
        0x00,
        static_cast<uint8_t>((transferBlocks >> 8) & 0xFF),
        static_cast<uint8_t>((transferBlocks >> 0) & 0xFF),
        0x00
    };

    return execute(cdb, 10, outData.data(), dataBytes, ScsiDirection::Read);
}

// ── Convenience: write10 ─────────────────────────────────────

ScsiResult ScsiPassthrough::write10(uint32_t lba,
                                     uint16_t transferBlocks,
                                     const std::vector<uint8_t>& data)
{
    uint32_t expectedBytes = (uint32_t)transferBlocks * SCSI_SECTOR_SIZE;
    if (data.size() < expectedBytes) {
        ScsiResult r;
        r.errorMessage = "Data buffer too small for requested block count";
        return r;
    }

    // WRITE(10) CDB (10 bytes)
    uint8_t cdb[10] = {
        0x2A,
        0x00,
        static_cast<uint8_t>((lba >> 24) & 0xFF),
        static_cast<uint8_t>((lba >> 16) & 0xFF),
        static_cast<uint8_t>((lba >>  8) & 0xFF),
        static_cast<uint8_t>((lba >>  0) & 0xFF),
        0x00,
        static_cast<uint8_t>((transferBlocks >> 8) & 0xFF),
        static_cast<uint8_t>((transferBlocks >> 0) & 0xFF),
        0x00
    };

    // DeviceIoControl requires non-const pointer; WRITE is safe here
    return execute(cdb, 10,
                   const_cast<uint8_t*>(data.data()),
                   expectedBytes,
                   ScsiDirection::Write);
}

// ── Static: enumerateDevices ─────────────────────────────────
//
// Tries PhysicalDrive0 through PhysicalDrive15.
// A more thorough approach would use SetupDi APIs to enumerate
// the device class GUID_DEVCLASS_DISKDRIVE, but this covers all
// practical cases for a single Adaptec card with one Akai attached.

std::vector<std::string> ScsiPassthrough::enumerateDevices()
{
    std::vector<std::string> result;
    result.reserve(8);

    for (int i = 0; i < 16; i++) {
        std::string path = "\\\\.\\PhysicalDrive" + std::to_string(i);

        HANDLE h = CreateFileA(
            path.c_str(),
            GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            nullptr,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            nullptr
        );

        if (h != INVALID_HANDLE_VALUE) {
            result.push_back(path);
            CloseHandle(h);
        }
    }

    return result;
}

#endif // _WIN32

// ── Non-Windows stubs ────────────────────────────────────────
// SCSI passthrough is Windows-only (Adaptec 29320LPE + DeviceIoControl).
// These stubs allow the non-SCSI layers (parser, structs) and the unit
// test runner to compile and link cleanly on macOS/Linux without any
// Windows SDK headers.  They always return failure / empty results.
#ifndef _WIN32
// Non-Windows stubs: ScsiPassthrough methods that link on macOS/Linux.
// SCSI I/O is Windows-only; these always return failure/empty.

ScsiPassthrough::ScsiPassthrough()  {}
ScsiPassthrough::~ScsiPassthrough() {}

bool ScsiPassthrough::open(const std::string&) { return false; }
void ScsiPassthrough::close()                  {}
bool ScsiPassthrough::isOpen() const           { return false; }

ScsiResult ScsiPassthrough::execute(
    const uint8_t*, uint8_t, void*, uint32_t, ScsiDirection, uint32_t)
{
    ScsiResult r;
    r.errorMessage = "SCSI passthrough not supported on this platform";
    return r;
}

ScsiResult ScsiPassthrough::inquiry(std::vector<uint8_t>& out)
{
    out.clear();
    return execute(nullptr, 0, nullptr, 0, ScsiDirection::None);
}

ScsiResult ScsiPassthrough::testUnitReady()
{
    return execute(nullptr, 0, nullptr, 0, ScsiDirection::None);
}

ScsiResult ScsiPassthrough::read10(
    uint32_t, uint16_t, std::vector<uint8_t>& out)
{
    out.clear();
    return execute(nullptr, 0, nullptr, 0, ScsiDirection::None);
}

ScsiResult ScsiPassthrough::write10(
    uint32_t, uint16_t, const std::vector<uint8_t>&)
{
    return execute(nullptr, 0, nullptr, 0, ScsiDirection::None);
}

std::vector<std::string> ScsiPassthrough::enumerateDevices()
{
    return {};
}

#endif // !_WIN32
