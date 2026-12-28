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


#ifndef INSTRUCTIONSPARSER_HPP_
#define INSTRUCTIONSPARSER_HPP_

#include <cstdint>
#include <cstddef>    // size_t
#include <cstdio>
#include <list>

#include "ethernetpacket.hpp"
#include "ipaddress.hpp"
#include "macaddress.hpp"
#include "linkable.hpp"
#include "parseexception.hpp"

class cParameterList;
class cParameter;
class cIPPacket;
class Protocol;
class ProtocolParameter;
struct ParameterSyntax;

class cInstructionParser
{
public:
    class cResult
    {
    public:
        cResult ()
        {
            clear ();
        }
        void clear (void)
        {
            timestamp = 0;
            isAbsolute = false;
            hasTimestamp = false;
            packets = nullptr;
        }

        bool hasTimestamp;
        uint64_t timestamp;
        bool isAbsolute;
        cLinkable* packets;
    };

    cInstructionParser (bool ipOptionalDestMAC);
    ~cInstructionParser ();
    void parse (Protocol& instruction, cResult& result, bool noEthHeader = false);
    static void printProtocolList (const char* proto = nullptr);

#ifdef WITH_UNITTESTS
// GCOVR_EXCL_START
        static void unitTest ();
// GCOVR_EXCL_STOP
#endif


private:
    // protocol specific parsers
    cLinkable* compileRAW  (Protocol& instruction, bool noEthHeader);
    cLinkable* compileETH  (Protocol& instruction);
    cLinkable* compileARP  (Protocol& instruction, bool isProbe = false, bool isGratuitous = false);
    cLinkable* compileIP   (Protocol& instruction, bool noEthHeader, bool isIPv6);
    cLinkable* compileUDP  (Protocol& instruction, bool noEthHeader, bool isIPv6);
#if 0
    cLinkable* compileVXLAN (Protocol& instruction, bool noEthHeader, bool isIPv6);
    cLinkable* compileVRRP (Protocol& instruction, bool noEthHeader, int version);
    cLinkable* compileSTP  (Protocol& instruction, bool noEthHeader, bool isRSTP = false, bool isTCN = false);
    cLinkable* compileIGMP (Protocol& instruction, bool noEthHeader, bool v3, bool query, bool report, bool leave);
    cLinkable* compileICMP (Protocol& instruction, bool noEthHeader);
    cLinkable* compileICMPWithEmbedded (Protocol& instruction, bool noEthHeader, uint8_t type);
    cLinkable* compileICMPRedirect (Protocol& instruction, bool noEthHeader);
    cLinkable* compileICMPPing (Protocol& instruction, bool noEthHeader, bool reply);
    cLinkable* compileTCP  (Protocol& instruction, bool noEthHeader, bool isIPv6);
    cLinkable* compileGRE (Protocol& instruction, bool noEthHeader, bool isIPv6);
    cLinkable* compileLLDP (Protocol& instruction, bool noEthHeader);
#endif
    // helpers
    bool   compileMacHeader (Protocol& instruction, cEthernetPacket* packet, bool noDestination, bool destIsOptional = false);
    size_t compileVLANTags  (Protocol& instruction, cEthernetPacket* packet);
    bool   parseIPv4Params  (Protocol& instruction, cIPPacket* packet, bool noDestinationIP = false);
    bool   parseIPv6Params  (Protocol& instruction, cIPPacket* packet, bool noDestinationIP = false);
    const uint8_t* compileEmbedded  (ProtocolParameter* emb, bool noEthHeader, size_t& len);
    cMacAddress getParameterOrOwnMac (Protocol& instruction, const ParameterSyntax& par) const;
    cIPv4  getParameterOrOwnIPv4 (Protocol& instruction, const ParameterSyntax& par) const;
    cIPv6  getParameterOrOwnIPv6 (Protocol& instruction, const ParameterSyntax& par) const;


    void throwParseException (const char* msg, const char* val, size_t valLen = 0, const char* details = nullptr);

    const char* m_currentInstruction;
    bool        m_ipOptionalDestMAC;
    unsigned    m_recursionDepth;
};


#endif /* INSTRUCTIONSPARSER_HPP_ */
