#include <stdlib/string.h>
#include <kernel/printer.h>
#include <kernel/utils.h>

using namespace kernel;

uint64 counter;

namespace std
{

/*
 *  Support move from right to left
 */
void* memmove(void* des, void* src, size_t size)
{        
    size_t numq = size >> 3;
    size_t numb = size & 0b111;
    uint32 i;
    if (des < src)
    {   
        uint64 *qdes = (uint64*)des;
        uint64 *qsrc = (uint64*)src;
        for (i = 0; i < numq; ++i)
        {
            qdes[i] = qsrc[i];
        }
        uint8 *bdes = (uint8*)(des + numq * 8);
        uint8 *bsrc = (uint8*)(src + numq * 8);
        for (i = 0; i < numb; ++i)
        {
            bdes[i] = bsrc[i];
        }
    }
    else if (des > src)
    {
        uint8 *bdes = (uint8*)des;
        uint8 *bsrc = (uint8*)src;
        for (size_t j = size; j > 0; --j)
        {
            bdes[j - 1] = bsrc[j - 1];
        }
    }
    return des;
}

void* memset(void* des, uint8 c, size_t size)
{
    size_t numq = size >> 3;
    uint16 cw = c;
    cw = (cw << 8) | c;
    uint32 cd = cw;
    cd = (cd << 16) | cw;
    uint64 cq = cd;
    cq = (cq << 32) | cd;
    uint64* qdes = (uint64*) des;
    for (int i = 0; i < numq; i++)
    {
        qdes[i] = cq;
    }
    size_t numb = size & 0b111;
    uint8 *bdes = (uint8*)(des + numq * 8);
    for(int i = 0; i < numb; i++)
    {
        bdes[i] = c;
    }
    return 0;
}

int memcmp(const void *ptr1, const void *ptr2, size_t num)
{
    const uint8 *a = (const uint8*)ptr1;
    const uint8 *b = (const uint8*)ptr2;
    for(size_t i = 0; i < num; i++)
    {
        if(a[i] != b[i])
        {
           return (int)a[i] - (int)b[i];
        }
    }
    return 0;
}

size_t strlen(const char *str)
{
    size_t size = 0;
    while(str[size] != '\0')
    {
        ++size;        
    }
    return size;
}

char *strncpy(char *dest, const char *src, size_t n)
{
    for (size_t i = 0; i < n; ++i)
    {
        dest[i] = src[i];
    }
}

}