// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#pragma once

// Geist is used for the small UI copy (body/caption/micro). The Geist binary
// header was never checked in with the project, so this shim aliases the
// embedded Montserrat face that ships in fonts.h. Declared after fonts.h in
// overlay.cpp, so the symbols already exist.
namespace Fonts {
    static const unsigned char* const geist_regular = montserrat_bold;
    static const unsigned int geist_regular_len = montserrat_bold_len;
}
