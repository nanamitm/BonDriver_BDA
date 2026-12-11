// Names that must match across components: the tuner semaphore, shared by
// BonDriver_BDA, the TBS6812 extension and tbs6812-board-mode, and the
// generated satellite channel name.
#include <windows.h>
#include <iostream>
#include <string>
#include "TunerSemaphore.h"
#include "ChannelName.h"

namespace {
int failures = 0;
void Check(bool condition, const char * what)
{
    if (!condition) {
        std::cout << "FAIL: " << what << "\n";
        ++failures;
    }
}

void TestSemaphoreName()
{
    // As IMoniker::GetDisplayName spells it, and as CDSFilterEnum::getDisplayName lowercases it
    const std::wstring raw = L"@device:pnp:\\\\?\\PCI#VEN_544D&DEV_6178&SUBSYS_00016812&REV_00#4&2B4C5A&0&00E0#{71985F48-1CA1-11D3-9CC8-00C04F7971E0}\\{A1B2C3D4-0000-1111-2222-333344445555}";
    const std::wstring lower = L"@device:pnp:\\\\?\\pci#ven_544d&dev_6178&subsys_00016812&rev_00#4&2b4c5a&0&00e0#{71985f48-1ca1-11d3-9cc8-00c04f7971e0}\\{a1b2c3d4-0000-1111-2222-333344445555}";
    const std::wstring expected = L"Global\\@device:pnp://?/pci#ven_544d&dev_6178&subsys_00016812&rev_00#4&2b4c5a&0&00e0#{71985f48-1ca1-11d3-9cc8-00c04f7971e0}/{a1b2c3d4-0000-1111-2222-333344445555}";
    Check(tuner_semaphore::Name(lower) == expected, "the BonDriver_BDA spelling gives the expected name");
    Check(tuner_semaphore::Name(raw) == expected, "the raw display name gives the same name as the lowercased one");

    // The object itself: a claim through either spelling sees the other one
    const HANDLE holder = ::CreateSemaphoreW(nullptr, 1, 1, tuner_semaphore::Name(lower).c_str());
    Check(holder != nullptr, "BonDriver_BDA-style semaphore is created");
    if (!holder) return;
    Check(::WaitForSingleObject(holder, 0) == WAIT_OBJECT_0, "BonDriver_BDA-style claim succeeds");
    const HANDLE other = ::CreateSemaphoreW(nullptr, 1, 1, tuner_semaphore::Name(raw).c_str());
    Check(other != nullptr && ::GetLastError() == ERROR_ALREADY_EXISTS, "a claim from the raw spelling opens the same semaphore");
    if (other) {
        Check(::WaitForSingleObject(other, 0) == WAIT_TIMEOUT, "a claim from the raw spelling sees the tuner in use");
        ::CloseHandle(other);
    }
    ::ReleaseSemaphore(holder, 1, nullptr);
    ::CloseHandle(holder);
}

void TestChannelName()
{
    Check(FormatSatelliteChannelName(L"BS", 11727480, L'R', L"8PSK") == L"BS/11727.480R/8PSK", "fractional MHz keeps its kHz part");
    Check(FormatSatelliteChannelName(L"CS", 12291000, L'L', L"QPSK") == L"CS/12291L/QPSK", "whole MHz has no fraction");
    Check(FormatSatelliteChannelName(L"S1", 3950005, L'H', L"QPSK") == L"S1/03950.005H/QPSK", "padding of MHz and kHz");
}
}

int wmain()
{
    TestSemaphoreName();
    TestChannelName();
    std::cout << (failures ? "FAIL" : "PASS") << ": tuner semaphore names match across spellings, generated satellite channel names\n";
    return failures ? 1 : 0;
}
