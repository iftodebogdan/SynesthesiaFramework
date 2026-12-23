/*=============================================================================
 * This file is part of the "GITechDemo" application
 * Copyright (C) Iftode Bogdan-Marius <iftode.bogdan@gmail.com>
 *
 *      File:   ArtistParameter.cpp
 *      Author: Bogdan Iftode
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
=============================================================================*/

#include "stdafx.h"

#include <typeinfo>
#include <gainput/gainput.h>
#include <gmtl/gmtl.h>
#include <Synesthesia3D/utils/Hash.h>

#include <SynesthesiaCore/render/ArtistParameter.h>
using namespace SynesthesiaCore;
using namespace std;

vector<ArtistParameter*>& ArtistParameter::GetParameterList()
{
    static vector<ArtistParameter*> arrParams;
    return arrParams;
}

const unsigned long long ArtistParameter::GetDropdownTypeHash()
{
    return S3DHASH("DROPDOWN");
}

const unsigned long long* ArtistParameter::GetTypeHashes()
{
    static const unsigned long long arrTypeHash[APDT_MAX] =
    {
        typeid(float).hash_code(),
        typeid(int).hash_code(),
        //typeid(unsigned int).hash_code(),
        typeid(bool).hash_code(),
        typeid(gmtl::Vec4f).hash_code(),
        GetDropdownTypeHash()
    };
    return arrTypeHash;
}

#define PARAM_IS_FLOAT()    (m_nTypeHash == GetTypeHashes()[APDT_FLOAT] || m_nTypeHash == GetTypeHashes()[APDT_GPU_FLOAT])
#define PARAM_IS_INT()      (m_nTypeHash == GetTypeHashes()[APDT_INT])
//#define PARAM_IS_UINT()     (m_nTypeHash == GetTypeHashes()[APDT_UINT])
#define PARAM_IS_BOOL()     (m_nTypeHash == GetTypeHashes()[APDT_BOOL])
#define PARAM_IS_DROPDOWN() (m_nTypeHash == GetTypeHashes()[APDT_DROPDOWN])
#define PARAM_IS(APDT_TYPE) (m_nTypeHash == GetTypeHashes()[APDT_TYPE])

ArtistParameter::ArtistParameter(
    const char* const name,
    const char* const desc,
    const char* const category,
    void* const param,
    void* const param2,
    const float step,
    const unsigned long long typeHash,
    const float defaultValue)
    : m_szName(name)
    , m_szDesc(desc)
    , m_szCategory(category)
    , m_pParam(param)
    , m_pParam2(param2)
    , m_fStepValue(step)
    , m_nTypeHash(typeHash)
    , m_fDefaultValue(defaultValue)
{
    GetParameterList().push_back(this);

    if (PARAM_IS_FLOAT())
    {
        GetParameterAsFloat() = m_fDefaultValue;
    }
    else if (PARAM_IS_INT())
    {
        GetParameterAsInt() = (int)m_fDefaultValue;
    }
    else if (PARAM_IS_BOOL())
    {
        GetParameterAsBool() = (bool)m_fDefaultValue;
    }
    else if (PARAM_IS_DROPDOWN())
    {
        GetDropdownIndex() = 0;
    }
    else
    {
        assert(false);
    }
}

ArtistParameter::~ArtistParameter()
{
    for (unsigned int i = 0; i < GetParameterList().size(); i++)
    {
        if (GetParameterList()[i] == this)
        {
            GetParameterList().erase(GetParameterList().begin() + i);
            break;
        }
    }
}

const ArtistParameter::ArtistParameterDataType ArtistParameter::GetDataType() const
{
    if (PARAM_IS_FLOAT())
    {
        return APDT_FLOAT;
    }
    else if (PARAM_IS_INT())
    {
        return APDT_INT;
    }
    //else if (PARAM_IS_UINT())
    //{
    //    return APDT_UINT;
    //}
    else if (PARAM_IS_BOOL())
    {
        return APDT_BOOL;
    }
    else if (PARAM_IS_DROPDOWN())
    {
        return APDT_DROPDOWN;
    }
    else
    {
        assert(false); // Support for data type hasn't been implemented!
        return APDT_NOT_SUPPORTED;
    }
}

const bool ArtistParameter::IsDataType(const ArtistParameter::ArtistParameterDataType type) const
{
    if (type >= 0 && type < APDT_MAX)
    {
        return PARAM_IS(type);
    }
    else
    {
        assert(false);
        return false;
    }
}

ArtistParameter* const ArtistParameter::GetParameterByIdx(const unsigned int idx)
{
    if (idx < GetParameterList().size())
    {
        return GetParameterList()[idx];
    }
    else
    {
        return nullptr;
    }
}
