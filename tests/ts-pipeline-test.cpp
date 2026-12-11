// TS packet sync, the TSMF/null-packet filter and the TS buffer FIFO of BonDriver_BDA.
#include <windows.h>
#include <iostream>
#include <vector>
#include "common.h"
#include "TSMF.h"
#include "TS_BUFF.h"

namespace {
int failures = 0;
void Check(bool condition, const char * what)
{
    if (!condition) {
        std::cout << "FAIL: " << what << "\n";
        ++failures;
    }
}

constexpr WORD NULL_PID = 0x1fff;

// count packets of packetSize bytes, every other one a null packet when withNulls
std::vector<BYTE> MakeStream(size_t count, size_t packetSize, bool withNulls)
{
    std::vector<BYTE> stream(count * packetSize, 0xff);
    for (size_t i = 0; i < count; i++) {
        BYTE * packet = stream.data() + i * packetSize;
        const WORD pid = (withNulls && (i % 2)) ? NULL_PID : WORD(0x100 + i);
        packet[0] = CTSMFParser::TS_PACKET_SYNC_BYTE;
        packet[1] = BYTE(pid >> 8);
        packet[2] = BYTE(pid);
        packet[3] = BYTE(0x10 | (i & 0x0f));
        packet[4] = BYTE(i);
    }
    return stream;
}

void TestSyncPacket()
{
    const auto aligned = MakeStream(8, 188, false);
    size_t truncate = 99, size = 0;
    Check(CTSMFParser::SyncPacket(aligned.data(), aligned.size(), &truncate, &size) && truncate == 0 && size == 188,
        "sync at offset 0 reports success with nothing to drop");

    std::vector<BYTE> shifted(7, 0x00);
    shifted.insert(shifted.end(), aligned.begin(), aligned.end());
    Check(CTSMFParser::SyncPacket(shifted.data(), shifted.size(), &truncate, &size) && truncate == 7 && size == 188,
        "sync after leading garbage drops the garbage");

    const auto fec = MakeStream(8, 204, false);
    Check(CTSMFParser::SyncPacket(fec.data(), fec.size(), &truncate, &size) && truncate == 0 && size == 204,
        "204-byte packets are recognised");

    Check(!CTSMFParser::SyncPacket(aligned.data(), 300, &truncate, &size) && truncate == 0,
        "too little data cannot sync and drops nothing");
}

void TestNullPacketFilter()
{
    CTSMFParser parser;
    parser.Disable();
    // Starts on a packet boundary and ends on one: everything is complete in this one buffer
    auto stream = MakeStream(10, 188, true);
    BYTE * out = nullptr;
    size_t outSize = 0;
    parser.ParseTsBuffer(stream.data(), stream.size(), &out, &outSize, TRUE);
    Check(out != nullptr && outSize == 5 * 188, "an aligned buffer yields all of its non-null packets at once");
    bool nullsGone = out != nullptr;
    for (size_t i = 0; out && i < outSize / 188; i++) {
        const BYTE * packet = out + i * 188;
        const WORD pid = WORD(((packet[1] << 8) | packet[2]) & 0x1fff);
        nullsGone = nullsGone && packet[0] == CTSMFParser::TS_PACKET_SYNC_BYTE && pid != NULL_PID && packet[4] == BYTE(i * 2);
    }
    Check(nullsGone, "only the null packets are removed, in order, and the last packet is not held back");
    delete[] out;

    // The next buffer continues where the first one ended
    auto more = MakeStream(4, 188, false);
    out = nullptr;
    outSize = 0;
    parser.ParseTsBuffer(more.data(), more.size(), &out, &outSize, TRUE);
    Check(out != nullptr && outSize == 4 * 188, "a following aligned buffer passes through whole");
    delete[] out;

    // 204-byte packets come out as 188-byte packets
    CTSMFParser fecParser;
    fecParser.Disable();
    auto fec = MakeStream(8, 204, false);
    out = nullptr;
    outSize = 0;
    fecParser.ParseTsBuffer(fec.data(), fec.size(), &out, &outSize, FALSE);
    Check(out != nullptr && outSize == 8 * 188, "204-byte packets are cut to 188 bytes");
    delete[] out;
}

void TestBuffer()
{
    {
        TS_BUFF buffer;
        buffer.SetSize(0, 0);
        BYTE data[3] = { 1, 2, 3 };
        for (BYTE i = 0; i < 3; i++)
            buffer.Add(new TS_DATA(&data[i], 1, TRUE));
        Check(buffer.Size() == 1, "a maximum count of 0 keeps the newest item");
        TS_DATA * item = buffer.Get();
        Check(item && item->Size == 1 && item->pbyBuff[0] == 3, "the item kept is the newest one");
        delete item;
    }
    {
        TS_BUFF buffer;
        buffer.SetSize(188 * 2, 4);
        const auto stream = MakeStream(10, 188, false);
        std::vector<BYTE> copy(stream);
        Check(buffer.AddData(copy.data(), copy.size()) == TRUE, "data is accepted");
        Check(buffer.Size() == 4, "overflow drops the oldest chunks");
        TS_DATA * item = buffer.Get();
        Check(item && item->Size == 188 * 2 && item->pbyBuff[4] == 2, "the oldest kept chunk starts at packet 2");
        delete item;
    }
}
}

int wmain()
{
    TestSyncPacket();
    TestNullPacketFilter();
    TestBuffer();
    std::cout << (failures ? "FAIL" : "PASS") << ": TS packet sync, null-packet filter at buffer boundaries, TS buffer overflow and zero maximum count\n";
    return failures ? 1 : 0;
}
