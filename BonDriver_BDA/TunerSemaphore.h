#pragma once

// The semaphore that marks a tuner in use. BonDriver_BDA, the TBS6812 extension
// and tbs6812-board-mode must all derive the same name: named objects are
// case-sensitive, so the display name is always lowercased here, whatever
// spelling the caller has.

#include <algorithm>
#include <cwctype>
#include <string>

namespace tuner_semaphore {

inline std::wstring Name(std::wstring displayName)
{
	std::transform(displayName.begin(), displayName.end(), displayName.begin(),
		[](wchar_t c) { return static_cast<wchar_t>(::towlower(c)); });
	// '\' separates the namespace from the name
	std::replace(displayName.begin(), displayName.end(), L'\\', L'/');
	return L"Global\\" + displayName;
}

}
