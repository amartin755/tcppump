// SPDX-License-Identifier: GPL-3.0-only
/*
 * TCPPUMP <https://github.com/amartin755/tcppump>
 * Copyright (C) 2012-2026 Andreas Martin (netnag@mailbox.org)
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */


#include <cctype>
#include <cstring>
#include <cstdlib>
#include <cerrno>

#include "parsehelper.hpp"
#include "bug.hpp"


const char* cParseHelper::skipWhitespaces (const char* p)
{
    while (isspace (*p))
        p++;

    return p;
}

const char* cParseHelper::nextTokenStart (const char* p, bool alpha, bool num, const char* accept)
{
    // ignore whitespaces
    p = skipWhitespaces(p);

    if ((alpha && isalpha (*p)) || (num && isdigit (*p)) || (accept && isOneOf (*p, accept)))
        return p;

    return nullptr;
}

const char* cParseHelper::nextTokenEnd (const char* p, bool alpha, bool num, const char* accept)
{
    while (*p != '\0')
    {
        if ((alpha && isalpha (*p)) || (num && isdigit (*p)) || (accept && isOneOf (*p, accept)))
            p++;
        else
            return p;
    }
    return p;
}

const char* cParseHelper::nextCharIgnoreWhitspaces (const char* p, char c)
{
    p = skipWhitespaces(p);
    return *p == c ? p : nullptr;
}

const char* cParseHelper::nextOneOf (const char* p, const char* accept)
{
    while (*p != '\0')
    {
        if (!isOneOf (*p, accept))
            p++;
        else
            return p;
    }
    return nullptr;
}

int cParseHelper::isOneOf (char c, const char* accept)
{
    BUG_ON (!accept);

    while (*accept != '\0')
        if (*accept++ == c)
            return 1;

    return 0;
}

/**
 * @brief Converts a hexadecimal string to a binary array.
 *
 * Converts a hex string representation into a array of bytes. Each pair of
 * hexadecimal characters is converted to a single byte value.
 *
 * @param hexString Pointer to a null-terminated hexadecimal string.
 *                  Must not be nullptr.
 * @param hexStringLen Optional length of the hex string. If 0, the length is
 *                     determined using std::strlen(). Default is 0.
 * @param binLength Output parameter that will contain the length of the 
 *                  binary data on successful conversion.
 *
 * @return A pointer to a dynamically allocated uint8_t array containing
 *         the binary data, or nullptr if:
 *         - The hex string length is 0
 *         - The hex string length is odd (not divisible by 2)
 *         - An exception occurs during conversion
 *
 * @note The caller is responsible for freeing the returned array with delete[].
 * @note Each pair of hex characters must be valid hexadecimal digits,
 *       otherwise the behavior depends on hexCharToInt() implementation.
 *
 * @see hexCharToInt()
 */
uint8_t* cParseHelper::hexStringToBin (const char* hexString, size_t hexStringLen, size_t& binLength)
{
    BUG_ON (!hexString);

    binLength = 0;

    size_t length = hexStringLen ? hexStringLen : std::strlen (hexString);

    if (!length || (length & 1))
        return nullptr;

    uint8_t* bin = new uint8_t[length / 2];

    try
    {
        for (size_t n = 0; n < length; n += 2)
        {
            bin[n/2] = hexCharToInt (hexString[n]) << 4 | hexCharToInt (hexString[n + 1]);
        }
    }
    catch (...)
    {
        delete[] bin;
        return nullptr;
    }

    binLength = length / 2;

    return bin;
}

/**
 * @brief Converts a hexadecimal string to a binary vector.
 *
 * Converts a hex string representation into a vector of bytes. Each pair of
 * hexadecimal characters is converted to a single byte value.
 *
 * @param hexString Pointer to a null-terminated hexadecimal string.
 *                  Must not be nullptr.
 * @param hexStringLen Optional length of the hex string. If 0, the length is
 *                     determined using std::strlen(). Default is 0.
 *
 * @return A pointer to a dynamically allocated std::vector<uint8_t> containing
 *         the binary data, or nullptr if:
 *         - The hex string length is 0
 *         - The hex string length is odd (not divisible by 2)
 *         - An exception occurs during conversion
 *
 * @note The caller is responsible for freeing the returned vector with delete.
 * @note Each pair of hex characters must be valid hexadecimal digits,
 *       otherwise the behavior depends on hexCharToInt() implementation.
 *
 * @see hexCharToInt()
 */
std::vector<uint8_t>* cParseHelper::hexStringToBin (const char* hexString, size_t hexStringLen)
{
    BUG_ON(!hexString);

    size_t length = hexStringLen ? hexStringLen : std::strlen(hexString);

    if (!length || (length & 1))
        return nullptr;

    auto* bin = new std::vector<uint8_t>(length / 2);

    try
    {
        uint8_t* binData = bin->data();
        for (size_t n = 0; n < length; n += 2)
        {
            *binData++ = (hexCharToInt(hexString[n]) << 4) | hexCharToInt(hexString[n + 1]);
        }
    }
    catch (...)
    {
        delete bin;
        return nullptr;
    }

    return bin;
}

bool cParseHelper::range (const char* p, size_t len, int base, uint64_t& begin, uint64_t& end)
{
    unsigned long long b, e;
    char* numend;

    BUG_ON (!p);

    //smallest valid range "[n-n]"
    if (len < 5)
        return false;

    if (*p != '[' || *(p + len - 1) != ']')
        return false;

    if (isspace (*(p + 1)))
        return false;
    errno = 0;
    b = strtoull (p + 1, &numend, base);
    if (errno == ERANGE || *numend != '-' || (numend + 1) >= (p + len))
        return false;
    if (isspace (*(numend + 1)))
        return false;
    errno = 0;
    e = strtoull (numend + 1, &numend, base);
    if (errno == ERANGE || *numend != ']' || numend >= (p + len))
        return false;
    if (b > e)
        return false;

    begin = b;
    end = e;
    return true;
}


/**
 * @brief Split a buffer into tokens using a single-character delimiter.
 *
 * Tokenize a non-null buffer of known length and return a vector of
 * std::string_view referencing each token. The input buffer is not
 * required to be NUL-terminated; the function uses the explicit
 * `length` parameter.
 *
 * @param data Pointer to the input buffer. Must not be nullptr.
 * @param length Number of bytes in `data` to process.
 * @param delimiter Character used to separate tokens.
 * @return std::vector<std::string_view> where each element is a view
 *         into the corresponding token inside `data`.
 *
 * @note Empty tokens are produced for consecutive delimiters or when a
 *       delimiter appears at the beginning or end of the buffer.
 * @note The returned string_views reference the original `data` buffer;
 *       the caller must ensure `data` remains valid for the lifetime of
 *       the returned views.
 */
std::vector<std::string_view> cParseHelper::tokenize(const char* data, std::size_t length, char delimiter)
{
    std::vector<std::string_view> tokens;

    std::size_t token_start = 0;

    for (std::size_t i = 0; i < length; ++i)
    {
        if (data[i] == delimiter)
        {
            tokens.emplace_back(data + token_start, i - token_start);
            token_start = i + 1;
        }
    }

    if (token_start <= length)
    {
        tokens.emplace_back(data + token_start, length - token_start);
    }

    return tokens;
}



#ifdef WITH_UNITTESTS
// GCOVR_EXCL_START

#include "console.hpp"

void cParseHelper::unitTest ()
{
    Console::PrintDebug("-- " __FILE__ " --\n");
    bool catched;

    size_t binLen;
    uint8_t* bin;
    binLen = (size_t)-1;
    BUG_IF_NOT (!hexStringToBin ("", 0, binLen));
    BUG_IF_NOT (!binLen);
    binLen = (size_t)-1;
    BUG_IF_NOT (!hexStringToBin ("1abcdef", 0, binLen));
    BUG_IF_NOT (!binLen);
    binLen = (size_t)-1;
    BUG_IF_NOT (!hexStringToBin ("abcdefg", 0, binLen));
    BUG_IF_NOT (!binLen);
    binLen = (size_t)-1;
    BUG_IF_NOT (!hexStringToBin ("1abcdefg", 0, binLen));
    BUG_IF_NOT (!binLen);
    binLen = (size_t)-1;
    BUG_IF_NOT ((bin = hexStringToBin ("0123456789abcdef", 0, binLen)));
    BUG_IF_NOT (binLen == 8);
    BUG_IF_NOT (!memcmp (bin, "\x01\x23\x45\x67\x89\xab\xcd\xef", binLen));
    binLen = (size_t)-1;
    delete[] bin;

    BUG_IF_NOT (!hexStringToBin ("", 0));
    BUG_IF_NOT (!hexStringToBin ("1abcdef", 0));
    BUG_IF_NOT (!hexStringToBin ("abcdefg", 0));
    BUG_IF_NOT (!hexStringToBin ("1abcdefg", 0));
    std::vector<uint8_t>* binVec;
    BUG_IF_NOT ((binVec = hexStringToBin ("0123456789abcdef", 0)));
    BUG_IF_NOT (binVec->size() == 8);
    BUG_IF_NOT (!memcmp (binVec->data(), "\x01\x23\x45\x67\x89\xab\xcd\xef", binVec->size()));
    BUG_IF_NOT ((binVec = hexStringToBin ("0123456789abcdef", 8)));
    BUG_IF_NOT (binVec->size() == 4);
    BUG_IF_NOT (!memcmp (binVec->data(), "\x01\x23\x45\x67", binVec->size()));
    delete binVec;

    BUG_IF_NOT (isOneOf ('a', "abcdef"));
    BUG_IF_NOT (isOneOf ('c', "abcdef"));
    BUG_IF_NOT (isOneOf ('f', "abcdef"));
    BUG_IF_NOT (!isOneOf ('r', "abcdef"));
    BUG_IF_NOT (!isOneOf ('r', ""));

    BUG_IF_NOT (*skipWhitespaces ("abc") == 'a');
    BUG_IF_NOT (*skipWhitespaces (" abc") == 'a');
    BUG_IF_NOT (*skipWhitespaces (" \t\nabc") == 'a');
    BUG_IF_NOT (*skipWhitespaces ("") == '\0');

    BUG_IF_NOT (!nextCharIgnoreWhitspaces (" abcd\tef\ng", 'f'));
    BUG_IF_NOT (!nextCharIgnoreWhitspaces (" abcd\tef\ng", 'b'));
    BUG_IF_NOT (*nextCharIgnoreWhitspaces (" abcd\tef\ng", 'a') == 'a');

    {
        const char s[] = "abc de-0f  ghi";
        const char* p = nullptr;
        p = nextKeyStart (s);
        BUG_IF_NOT (p == &s[0]);
        p = nextKeyEnd (p);
        BUG_IF_NOT (p == &s[3]);
        p = nextKeyStart (p);
        BUG_IF_NOT (p == &s[4]);
        p = nextKeyEnd (p);
        BUG_IF_NOT (p == &s[9]);
        p = nextKeyStart (p);
        BUG_IF_NOT (p == &s[11]);
        p = nextKeyEnd (p);
        BUG_IF_NOT (p == &s[14]);
    }
    {
        const char s[] = "  abc \tde-0f  ghi";
        const char* p = nullptr;
        p = nextKeyStart (s);
        BUG_IF_NOT (p == &s[2]);
        p = nextKeyEnd (p);
        BUG_IF_NOT (p == &s[5]);
        p = nextKeyStart (p);
        BUG_IF_NOT (p == &s[7]);
        p = nextKeyEnd (p);
        BUG_IF_NOT (p == &s[12]);
        p = nextKeyStart (p);
        BUG_IF_NOT (p == &s[14]);
        p = nextKeyEnd (p);
        BUG_IF_NOT (p == &s[17]);
    }
    {
        const char s[] = "a b c ";
        const char* p = nullptr;
        p = nextKeyStart (s);
        BUG_IF_NOT (p == &s[0]);
        p = nextKeyEnd (p);
        BUG_IF_NOT (p == &s[1]);
        p = nextKeyStart (p);
        BUG_IF_NOT (p == &s[2]);
        p = nextKeyEnd (p);
        BUG_IF_NOT (p == &s[3]);
        p = nextKeyStart (p);
        BUG_IF_NOT (p == &s[4]);
        p = nextKeyEnd (p);
        BUG_IF_NOT (p == &s[5]);
    }
    {
        const char s[] = "-a";
        const char* p;
        p = nextKeyStart (s);
        BUG_IF_NOT (!p);
    }
    {
        const char s[] = "5a";
        const char* p;
        p = nextKeyStart (s);
        BUG_IF_NOT (!p);
    }
    {
        const char s[] = "abc";
        const char* p;
        p = nextOneOf (s, "abc");
        BUG_ON (p++ != &s[0]);
        p = nextOneOf (p, "abc");
        BUG_ON (p++ != &s[1]);
        p = nextOneOf (p, "abc");
        BUG_ON (p++ != &s[2]);
    }
    {
        BUG_ON (nextOneOf ("", "") != nullptr);
    }
    {
        BUG_ON (nextOneOf ("kjshue98ho-d,fhiz", "<") != nullptr);
    }
    {
        const char s[] = "asllkmvlk908sulkXkdlkjsd09jl3YkdoiasdjlkZ";
        const char* p;
        p = nextOneOf (s, "XYZ");
        BUG_ON (*p++ != 'X');
        p = nextOneOf (p, "XYZ");
        BUG_ON (*p++ != 'Y');
        p = nextOneOf (p, "XYZ");
        BUG_ON (*p++ != 'Z');
        BUG_ON (nextOneOf (s, "J") != nullptr);
    }

    struct testcase_t
    {
        const char* range;
        int base;
        uint64_t begin;
        uint64_t end;
        bool ret;
    };

    const testcase_t ranges[] = {
        {
            "[1-2]",
            0,
            1,
            2,
            true
        },
        {
            "[1-2]",
            10,
            1,
            2,
            true
        },
        {
            "[1b-cd]",
            16,
            0x1b,
            0xcd,
            true
        },
        {
            "[0x1b-0xcd]",
            0,
            0x1b,
            0xcd,
            true
        },
        {
            "[0x1b-100]",
            0,
            0x1b,
            100,
            true
        },
        {
            "[1-2",
            0,
            1,
            2,
            false
        },
        {
            "1-2]",
            0,
            1,
            2,
            false
        },
        {
            "[1 -2]",
            0,
            1,
            2,
            false
        },
        {
            "[1- 2]",
            0,
            1,
            2,
            false
        },
        {
            "[1 - 2]",
            0,
            1,
            2,
            false
        },
        { // 10
            "[ 1-2]",
            0,
            1,
            2,
            false
        },
        {
            "[1-2 ]",
            0,
            1,
            2,
            false
        },
        {
            " [1-2]",
            0,
            1,
            2,
            false
        },
        {
            "[1-2] ",
            0,
            1,
            2,
            false
        },
        {
            "[1-]",
            0,
            1,
            2,
            false
        },
        {
            "[1- ] ",
            0,
            1,
            2,
            false
        },
        {
            "[ -2]",
            0,
            1,
            2,
            false
        },
        { // 17
            "[-2]",
            0,
            1,
            2,
            false
        },
        {
            "[-]",
            0,
            1,
            2,
            false
        },
        {
            "[]",
            0,
            1,
            2,
            false
        },
        { // 20
            "[",
            0,
            1,
            2,
            false
        },
        {
            "]",
            0,
            1,
            2,
            false
        },
        {
            "",
            0,
            1,
            2,
            false
        },
        {
            " ",
            0,
            1,
            2,
            false
        },
        {
            "[1--2]",
            0,
            1,
            uint64_t(-2),
            true
        },
        {
            "[-1-2]",
            0,
            uint64_t(-1),
            2,
            false
        },
        {
            "[1r-2]",
            0,
            0,
            0,
            false
        },
        {
            "[1-2t]",
            0,
            0,
            0,
            false
        },
        {
            "[1a-2]",
            10,
            0,
            0,
            false
        },
        {
            "[1-2a]",
            10,
            0,
            0,
            false
        },
    };

    for (unsigned n = 0; n < sizeof(ranges)/sizeof(ranges[0]); n++)
    {
        uint64_t begin = 0;
        uint64_t end = 0;
        Console::PrintDebug("range %d: ", n);
        BUG_ON (range (ranges[n].range, std::strlen (ranges[n].range), ranges[n].base, begin, end) != ranges[n].ret);
        if (ranges[n].ret)
            BUG_ON (begin != ranges[n].begin || end != ranges[n].end);
        else
            BUG_ON (begin != 0 || end != 0);
        Console::PrintDebug("\r");
    }

    BUG_ON (hexCharToInt ('0') != 0);
    BUG_ON (hexCharToInt ('1') != 1);
    BUG_ON (hexCharToInt ('2') != 2);
    BUG_ON (hexCharToInt ('3') != 3);
    BUG_ON (hexCharToInt ('4') != 4);
    BUG_ON (hexCharToInt ('5') != 5);
    BUG_ON (hexCharToInt ('6') != 6);
    BUG_ON (hexCharToInt ('7') != 7);
    BUG_ON (hexCharToInt ('8') != 8);
    BUG_ON (hexCharToInt ('9') != 9);
    BUG_ON (hexCharToInt ('a') != 10);
    BUG_ON (hexCharToInt ('b') != 11);
    BUG_ON (hexCharToInt ('c') != 12);
    BUG_ON (hexCharToInt ('d') != 13);
    BUG_ON (hexCharToInt ('e') != 14);
    BUG_ON (hexCharToInt ('f') != 15);
    BUG_ON (hexCharToInt ('A') != 10);
    BUG_ON (hexCharToInt ('B') != 11);
    BUG_ON (hexCharToInt ('C') != 12);
    BUG_ON (hexCharToInt ('D') != 13);
    BUG_ON (hexCharToInt ('E') != 14);
    BUG_ON (hexCharToInt ('F') != 15);
    try
    {
        BUG_ON (hexCharToInt ('0'-1) != (uint8_t)255);
        BUG_ON (hexCharToInt ('9'+1) != (uint8_t)255);
        BUG_ON (hexCharToInt ('a'-1) != (uint8_t)255);
        BUG_ON (hexCharToInt ('f'+1) != (uint8_t)255);
        BUG_ON (hexCharToInt ('A'-1) != (uint8_t)255);
        BUG_ON (hexCharToInt ('F'+1) != (uint8_t)255);
    }
    catch(...)
    {
    }

    BUG_ON (decCharToInt ('0') != 0);
    BUG_ON (decCharToInt ('1') != 1);
    BUG_ON (decCharToInt ('2') != 2);
    BUG_ON (decCharToInt ('3') != 3);
    BUG_ON (decCharToInt ('4') != 4);
    BUG_ON (decCharToInt ('5') != 5);
    BUG_ON (decCharToInt ('6') != 6);
    BUG_ON (decCharToInt ('7') != 7);
    BUG_ON (decCharToInt ('8') != 8);
    BUG_ON (decCharToInt ('9') != 9);

    try
    {
        BUG_ON (decCharToInt ('0'-1) != (uint8_t)255);
        BUG_ON (decCharToInt ('9'+1) != (uint8_t)255);
    }
    catch(...)
    {
    }

    {
        const char s[] = "1.2.3.4";
        size_t len = sizeof (s)-1;
        auto tokens = tokenize (s, len, '.');
        BUG_ON (tokens.size() != 4);
        BUG_ON (tokens[0] != "1");
        BUG_ON (tokens[1] != "2");
        BUG_ON (tokens[2] != "3");
        BUG_ON (tokens[3] != "4");
    }
    {
        const char s[] = "10.2.300.4";
        size_t len = sizeof (s)-1;
        auto tokens = tokenize (s, len, '.');
        BUG_ON (tokens.size() != 4);
        BUG_ON (tokens[0] != "10");
        BUG_ON (tokens[1] != "2");
        BUG_ON (tokens[2] != "300");
        BUG_ON (tokens[3] != "4");
    }
    {
        const char s[] = "10:2:300:";
        size_t len = sizeof (s)-1;
        auto tokens = tokenize (s, len, ':');
        BUG_ON (tokens.size() != 4);
        BUG_ON (tokens[0] != "10");
        BUG_ON (tokens[1] != "2");
        BUG_ON (tokens[2] != "300");
        BUG_ON (tokens[3] != "");
    }
    {
        const char s[] = "10:2::300:";
        size_t len = sizeof (s)-1;
        auto tokens = tokenize (s, len, ':');
        BUG_ON (tokens.size() != 5);
        BUG_ON (tokens[0] != "10");
        BUG_ON (tokens[1] != "2");
        BUG_ON (tokens[2] != "");
        BUG_ON (tokens[3] != "300");
        BUG_ON (tokens[4] != "");
    }
    {
        const char s[] = "10:2:300:";
        size_t len = sizeof (s)-1;
        auto tokens = tokenize (s, len, '-');
        BUG_ON (tokens.size() != 1);
        BUG_ON (tokens[0] != "10:2:300:");
    }

    {
        char str[4];

        for (int n = 0; n < 256; n++)
        {
            sprintf (str, "%d", n);
            BUG_ON (strToUint8 (str, std::strlen(str), 10) != n);
        }
        for (int n = 0; n < 256; n++)
        {
            sprintf (str, "%01d", n);
            BUG_ON (strToUint8 (str, std::strlen(str), 10) != n);
        }
        for (int n = 0; n < 256; n++)
        {
            sprintf (str, "%02d", n);
            BUG_ON (strToUint8 (str, std::strlen(str), 10) != n);
        }
        for (int n = 0; n < 256; n++)
        {
            sprintf (str, "%x", n);
            BUG_ON (strToUint8 (str, std::strlen(str), 16) != n);
        }
        for (int n = 0; n < 256; n++)
        {
            sprintf (str, "%02x", n);
            BUG_ON (strToUint8 (str, std::strlen(str), 16) != n);
        }
    }

    try
    {
        catched = false;
        strToUint8 ("256", 3, 10);
    }
    catch(...)
    {
        catched = true;
    }
    BUG_ON (!catched);
    try
    {
        catched = false;
        strToUint8 ("256", 3, 16);
    }
    catch(...)
    {
        catched = true;
    }
    BUG_ON (!catched);
    try
    {
        catched = false;
        strToUint8 ("1000", 4, 10);
    }
    catch(...)
    {
        catched = true;
    }
    BUG_ON (!catched);
    try
    {
        catched = false;
        strToUint8 ("", 0, 10);
    }
    catch(...)
    {
        catched = true;
    }
    BUG_ON (!catched);
    try
    {
        catched = false;
        strToUint8 ("", 0, 16);
    }
    catch(...)
    {
        catched = true;
    }
    BUG_ON (!catched);
    try
    {
        catched = false;
        strToUint8 ("1255", 4, 10);
    }
    catch(...)
    {
        catched = true;
    }
    BUG_ON (!catched);
    try
    {
        catched = false;
        strToUint8 ("1ff", 3, 16);
    }
    catch(...)
    {
        catched = true;
    }
    BUG_ON (!catched);
    try
    {
        catched = false;
        strToUint8 ("1x", 2, 10);
    }
    catch(...)
    {
        catched = true;
    }
    BUG_ON (!catched);
    try
    {
        catched = false;
        strToUint8 ("1x", 2, 16);
    }
    catch(...)
    {
        catched = true;
    }
    BUG_ON (!catched);

    // TODO much more detailed tests
}
// GCOVR_EXCL_STOP
#endif
