// SPDX-License-Identifier: GPL-3.0-only
/*
 * TCPPUMP <https://github.com/amartin755/tcppump>
 * Copyright (C) 2012-2025 Andreas Martin (netnag@mailbox.org)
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


#ifndef UUID_HPP
#define UUID_HPP

#include <cstdint>
#include <cstring>
#include <stdexcept>

#include "bug.hpp"

//UUID as defined in RFC9562

class cUUID
{
public:
    static cUUID fromMD5 (const uint8_t* md5)
    {
        return cUUID (md5, 3);
    }
    static cUUID fromSHA1 (const uint8_t* sha1)
    {
        return cUUID (sha1, 5);
    }
    static cUUID fromString (const std::string& str)
    {
        return cUUID (str.c_str(), str.size());
    }
    static cUUID fromZero ()
    {
        return cUUID ();
    }
    static cUUID fromRandom ()
    {
        cUUID uuid;
        uuid.setRandom ();
        return uuid;
    }

    cUUID ()
    {
        std::memset (&m_uuid, 0, sizeof(m_uuid));
    }

    cUUID (const char* str, size_t len = 0)
    {
        //xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx

        if (!len)
            len = std::strlen (str);

        if (unlikely (len != stringSize()))
            throw std::out_of_range ("invalid uuid string length");

        int n;
        int index = 0;
        char nibbles[3] = {0,0,0};

        for (n = 0; str[n] && n < 36; n++)
        {
            if (str[n] == '-')
            {
                if (unlikely(n != 8 && n != 13 && n != 18 && n != 23))
                    throw std::out_of_range ("invalid uuid string");
                else
                    continue;
            }
            if (unlikely (!isxdigit (str[n])))
            {
                throw std::out_of_range ("invalid uuid string");
            }
            nibbles [index & 1] = str[n];
            if (index & 1)
            {
                m_uuid.asArray[index >> 1] = (uint8_t)strtoul (nibbles, nullptr, 16);
            }
            index++;
        }
    }

    cUUID (std::string& str) : cUUID (str.c_str(), str.size())
    {
    }

    int version () const
    {
        return (m_uuid.asArray[6] >> 4 & 0x0F);
    }

    const uint8_t* asArray () const
    {
        return m_uuid.asArray;
    }

    std::string asString () const
    {
        // TODO when we have std::format we don't need to copy anymore
        char uuid[16*2+4+1];
        snprintf (uuid, sizeof (uuid), 
            "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x", 
            m_uuid.asArray[0],
            m_uuid.asArray[1],
            m_uuid.asArray[2],
            m_uuid.asArray[3],
            m_uuid.asArray[4],
            m_uuid.asArray[5],
            m_uuid.asArray[6],
            m_uuid.asArray[7],
            m_uuid.asArray[8],
            m_uuid.asArray[9],
            m_uuid.asArray[10],
            m_uuid.asArray[11],
            m_uuid.asArray[12],
            m_uuid.asArray[13],
            m_uuid.asArray[14],
            m_uuid.asArray[15]
        );
        return std::string (uuid);
    }

    void setRandom ()
    {
        m_uuid.asInt64[0] = cRandom::rand<uint64_t>();
        m_uuid.asInt64[1] = cRandom::rand<uint64_t>();
        // set version and variant field
        m_uuid.asArray[6] = (m_uuid.asArray[6] & 0x0f) | 4;
        m_uuid.asArray[8] = (m_uuid.asArray[8] & 0x3f) | 0x80;
    }

    void setAt (size_t offset, uint8_t value)
    {
        BUG_ON (offset >= size());
        if (likely(offset < size()))
        {
            m_uuid.asArray[offset] = value;
        }

    }

    static constexpr size_t stringSize ()
    {
        return sizeof ("xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx")-1;
    }
    static constexpr size_t size ()
    {
        return sizeof (cUUID::m_uuid);
    }
    bool operator== (const cUUID& b) const
    {
        return !std::memcmp (&m_uuid, &b.m_uuid, sizeof(m_uuid));
    }
    bool operator!= (const cUUID& b) const
    {
        return std::memcmp (&m_uuid, &b.m_uuid, sizeof(m_uuid));
    }
    bool operator== (const std::string& b) const
    {
        return asString() == b;
    }
    bool operator!= (const std::string& b) const
    {
        return asString() != b;
    }

private:
    cUUID (const uint8_t* uuid, uint8_t version = 0)
    {
        std::memcpy (m_uuid.asArray, uuid, sizeof (m_uuid.asArray));
        if (version > 0 && version < 16)
        {
            // set version field
            m_uuid.asArray[6] = (m_uuid.asArray[6] & 0x0f) | version;
            // set variant field
            m_uuid.asArray[8] = (m_uuid.asArray[8] & 0x3f) | 0x80;
        }
    }
    union uuid
    {
        uint64_t asInt64[2];
        uint8_t asArray[16];

    }m_uuid;

#ifdef WITH_UNITTESTS
// GCOVR_EXCL_START
public:
    static void unitTest ()
    {
        std::string uuidString ("00112233-4455-6677-8899-aabbccddeeff");
        uint8_t uuidArray[] = {0,0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88,0x99,0xaa,0xbb,0xcc,0xdd,0xee,0xff};
        cUUID uuid = cUUID::fromString (uuidString);

        BUG_ON (std::memcmp (uuid.asArray (), uuidArray, sizeof (uuidArray)));
        BUG_ON (uuid.asString() != uuidString);

        const std::vector<std::string> badStrings = {
            "0011223-4455-6677-8899-aabbccddeeff",
            "00112233-445-6677-8899-aabbccddeeff",
            "00112233-4455-667-8899-aabbccddeeff",
            "00112233-4455-6677-889-aabbccddeeff",
            "00112233-4455-6677-8899-aabbccddeef",
            "0011223344-4455-6677-8899-aabbccddeeff",
            "00112233-445566-6677-8899-aabbccddeeff",
            "00112233-4455-667788-8899-aabbccddeeff",
            "00112233-4455-6677-8899aa-aabbccddeeff",
            "00112233-4455-6677-8899-aabbccddeeff00",
            "001122-445566-6677-8899-aabbccddeeff",
            "00112233-44-667788-8899-aabbccddeeff",
            "00112233-4455-66-889900-aabbccddeeff",
            "00112233-4455-6677-88-aabbccddeeff00",
            "0011r233-4455-6677-8899-aabbccddeeff",
            "00112233-4y55-6677-8899-aabbccddeeff",
            "00112233-4455-6x77-8899-aabbccddeeff",
            "00112233-4455-6677-88z9-aabbccddeeff",
            "00112233-4455-6677-8899-aabbccddeoff",
            "0011223--4455-6677-8899-aabbccddeeff",
            "00112233-4455-6677-8899-aabb-cddeeff",
            "00112233-4455-6677-88-9-aabbccddeeff",
            "00112233-4455-66-7-8899-aabbccddeeff",
            "        -    -    -    -            ",
            "",
            "1"
        };

        for (const auto& bad : badStrings)
        {
            try
            {
                cUUID uuid = cUUID::fromString (bad);
                BUG ("expected to throw");
                (void)uuid;
            }
            catch (...)
            {
            }
        }
        
    }
// GCOVR_EXCL_STOP
#endif

};
#endif