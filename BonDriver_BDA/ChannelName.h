#pragma once

// The name a satellite channel gets when the INI gives it none,
// such as "BS/11727.480R/8PSK" or "BS/12000R/8PSK".

#include "common.h"

#include <string>
#include <tchar.h>

inline std::basic_string<TCHAR> FormatSatelliteChannelName(const TCHAR * satellite, long frequencyKHz, TCHAR polarisation, const TCHAR * modulation)
{
	const long mhz = frequencyKHz / 1000;
	const long khz = frequencyKHz % 1000;
	if (khz == 0)
		return common::TStringPrintf(_T("%s/%05ld%c/%s"), satellite, mhz, polarisation, modulation);
	return common::TStringPrintf(_T("%s/%05ld.%03ld%c/%s"), satellite, mhz, khz, polarisation, modulation);
}
