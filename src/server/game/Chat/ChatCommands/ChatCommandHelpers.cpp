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

#include "ChatCommandHelpers.h"
#include "Chat.h"
#include "Language.h"

void Acore::Impl::ChatCommands::SendErrorMessageToHandler(ChatHandler* handler, std::string_view str)
{
    handler->SendSysMessage(str);
    handler->SetSentErrorMessage(true);
}

std::string Acore::Impl::ChatCommands::GetAcoreString(ChatHandler const* handler, AcoreStrings which)
{
    return handler->GetAcoreString(which);
}

std::string Acore::Impl::ChatCommands::GetEitherText(ChatHandler const* handler)
{
    return GetAcoreString(handler, LANG_CMDPARSER_EITHER);
}

std::string Acore::Impl::ChatCommands::GetOrText(ChatHandler const* handler)
{
    return GetAcoreString(handler, LANG_CMDPARSER_OR);
}

std::string Acore::Impl::ChatCommands::GetInvalidUtf8Error(ChatHandler const* handler)
{
    return GetAcoreString(handler, LANG_CMDPARSER_INVALID_UTF8);
}

std::string Acore::Impl::ChatCommands::GetInvalidLinkDataError(ChatHandler const* handler)
{
    return GetAcoreString(handler, LANG_CMDPARSER_LINKDATA_INVALID);
}

std::string Acore::Impl::ChatCommands::GetInvalidValueError(ChatHandler const* handler, std::string_view value,
    std::string_view typeName)
{
    return FormatAcoreString(handler, LANG_CMDPARSER_STRING_VALUE_INVALID, value, typeName);
}

std::string Acore::Impl::ChatCommands::GetExactSequenceError(ChatHandler const* handler, std::string_view expected,
    std::string_view actual)
{
    return FormatAcoreString(handler, LANG_CMDPARSER_EXACT_SEQ_MISMATCH, expected, actual);
}
