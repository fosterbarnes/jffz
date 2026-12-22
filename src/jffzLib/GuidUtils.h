#pragma once

// GDI+ headers trigger warning 4458, declaration hides class member.
#pragma warning(push)
#pragma warning(disable : 4458)
#include "gdiplus.h"
#pragma warning(pop)

namespace std
{
    template<>
    struct hash<GUID>
    {
        size_t operator()(const GUID& Value) const
        {
            RPC_STATUS status = RPC_S_OK;
            // Make a copy of the Value to avoid using const_cast to cast away cost - workaround C26492
            GUID copy = Value;
            return ::UuidHash(&copy, &status);
        }
    };
}

inline bool operator<(const GUID& guid1, const GUID& guid2)
{
    if (guid1.Data1 != guid2.Data1)
    {
        return guid1.Data1 < guid2.Data1;
    }
    if (guid1.Data2 != guid2.Data2)
    {
        return guid1.Data2 < guid2.Data2;
    }
    if (guid1.Data3 != guid2.Data3)
    {
        return guid1.Data3 < guid2.Data3;
    }
    for (int i = 0; i < 8; i++)
    {
        if (guid1.Data4[i] != guid2.Data4[i])
        {
            return guid1.Data4[i] < guid2.Data4[i];
        }
    }
    return false;
}
