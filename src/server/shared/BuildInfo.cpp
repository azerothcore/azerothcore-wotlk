/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "BuildInfo.h"
#include "GitRevision.h"
#include "MySQLThreading.h"
#include "StringFormat.h"
#include <boost/version.hpp>
#include <openssl/crypto.h>
#include <openssl/opensslv.h>

std::vector<std::string> Acore::GetBuildInfo()
{
    uint32 const mysqlVersion = MySQL::GetLibraryVersion();

    return
    {
        StringFormat("Using SSL version: {} (library: {})", OPENSSL_VERSION_TEXT, OpenSSL_version(OPENSSL_VERSION)),
        StringFormat("Using Boost version: {}.{}.{}",
            BOOST_VERSION / 100000, BOOST_VERSION / 100 % 1000, BOOST_VERSION % 100),
        StringFormat("Using CMake version: {}", GitRevision::GetCMakeVersion()),
        StringFormat("Using MySQL version: {}.{}.{} ({})",
            mysqlVersion / 10000, mysqlVersion / 100 % 100, mysqlVersion % 100, mysqlVersion),
        StringFormat("Found MySQL Executable: {}", GitRevision::GetMySQLExecutable()),
        StringFormat("Compiled on: {}", GitRevision::GetHostOSVersion())
    };
}
