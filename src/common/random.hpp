// SPDX-License-Identifier: GPL-3.0-only
/*
 * TCPPUMP <https://github.com/amartin755/tcppump>
 * Copyright (C) 2012-2021 Andreas Martin (netnag@mailbox.org)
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


#ifndef RANDOM_HPP_
#define RANDOM_HPP_

#include <cstdint>

class cRandom
{
public:
    static cRandom* create (void);
    static void destroy (void);
    static uint64_t rand64 (uint64_t min = 0, uint64_t max = static_cast<int64_t>(0xffffffffffffffff))
    {
        return rand (min, max);
    }
    static uint32_t rand32 (uint32_t min = 0, uint32_t max = 0xffffffff)
    {
        return (uint32_t)rand (min, max);
    }
    static uint16_t rand16 (uint16_t min = 0, uint16_t max = 0xffff)
    {
        return (uint16_t)rand (min, max);
    }
    static uint8_t  rand8 (uint8_t min = 0, uint8_t max = 0xff)
    {
        return (uint8_t)rand (min, max);
    }
    static void rand (void* p, size_t len);
    static void setCounterMode (unsigned startValue);

#ifdef WITH_UNITTESTS
// GCOVR_EXCL_START
    static void unitTest ();
// GCOVR_EXCL_STOP
#endif

private:
    cRandom ();
    uint64_t pseudoRandom (void);
    uint64_t sequence (void);
    static uint64_t rand (uint64_t min = 0, uint64_t max = 0xffffffff);
    static cRandom* instance;
    bool countOnly;
    uint64_t seq;
};

#endif /* RANDOM_HPP_ */
