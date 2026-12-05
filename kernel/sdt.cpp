#include <kernel/sdt.h>
#include <kernel/utils.h>
#include <stdlib/string.h>
#include <kernel/printer.h>
#include <kernel/multiboot.h>

using namespace kernel;

SDT::SDT()
    :rsdpDescriptor(nullptr)
    ,rsdt(nullptr)
    ,xsdt(nullptr)
    ,madt(nullptr)
{
    SDT::instance = this;
}

IMPL_MODULE_INSTANCE(SDT)

void SDT::initialize()
{
    // RSDP comes from the Multiboot2 ACPI tag instead of scanning the BIOS area
    // (0xE0000-0xFFFFF): that area is not guaranteed under UEFI, the tag is on both.
    rsdpDescriptor = (RSDPDescriptor*)Multiboot::getInstance()->getRSDP();
    if (rsdpDescriptor == nullptr || !checksum())
    {
        rsdpDescriptor = nullptr;
        return;
    }
    parse();
//    view();
}

void SDT::parse()
{
    // ACPI 2.0+ (revision >= 2) adds the 64-bit XSDT; revision 0 has only the RSDT.
    if (rsdpDescriptor->revision >= 2 && rsdpDescriptor->xsdtAddress)
        parseXSDT();
    else
        parseRSDT();
}

bool SDT::checksum()
{
    // ACPI 1.0 RSDP is 20 bytes and has no length field (tag 14 holds only those
    // 20 bytes); revision >= 2 covers `length` bytes including the extended part.
    uint32 size = rsdpDescriptor->revision >= 2 ? rsdpDescriptor->length : 20;
    uint8 sum = 0;
    for (uint32 i = 0; i < size; i++)
    {
        sum += ((uint8*)rsdpDescriptor)[i];
    }
    return !sum;
}

void SDT::parseRSDT()
{
    rsdt = (RSDT *) rsdpDescriptor->rsdtAddress;
    uint8 numTable = (rsdt->h.length - sizeof(rsdt->h)) / 4;

    for (int i = 0; i < numTable; i++)
    {
        ACPISDTHeader *h = (ACPISDTHeader *)rsdt->nextSDT[i];
        if (!std::memcmp(h->signature, "APIC", 4))
        {
            madt = h;
            parseMADT();
        }
    }
}

void SDT::parseXSDT()
{
    xsdt = (XSDT *) rsdpDescriptor->xsdtAddress;
    uint8 numTable = (xsdt->h.length - sizeof(xsdt->h)) / 8;
    printf("\n Address: %d, Entries %d, %s, %d, %d", xsdt, numTable, xsdt->h.signature, xsdt->h.length, sizeof(xsdt->h));

    for (int i = 0; i < numTable; i++)
    {
        ACPISDTHeader *h = (ACPISDTHeader *)xsdt->nextSDT[i];
        if (!std::memcmp(h->signature, "APIC", 4))
        {
            madt = h;
            parseMADT();
        }
    }
}

void SDT::parseMADT()
{
    madtHeader = (MADTHeader*)((void*)madt + sizeof(ACPISDTHeader));
//    printf("\n MADT Header: LAPIC Address %p %b ", madtHeader->localAPICAddress, madtHeader->flags);
    void *descriptorEntries = (void*)madt + sizeof(ACPISDTHeader) + sizeof(MADTHeader);
    
    while (descriptorEntries < (void*)madt + madt->length) {
//        printf("\n Entry type: %d %d", *((uint8*)descriptorEntries), descriptorEntries);
        switch(*((uint8*)descriptorEntries)) {
        case 0: 
            localApicDescriptors.push_back((LAPICDescriptor*)descriptorEntries);
            break;
        case 1: 
            ioApicDescriptors.push_back((IOAPICDescriptor*)descriptorEntries);
            break;
        case 5:
            break;
        }
        descriptorEntries += *((uint8*) (descriptorEntries + 1));      
    }
}

MADTHeader* SDT::getMADTHeader()
{
    return madtHeader;
}

std::Vector<LAPICDescriptor*> SDT::getLAPICDescriptors()
{
    return localApicDescriptors;
}

std::Vector<IOAPICDescriptor*> SDT::getIOAPICDescriptors()
{
    return ioApicDescriptors;
}

void SDT::view()
{
    printf("\n Total LAPIC item: %d ", localApicDescriptors.size());
    printf("\n Total IOAPIC item: %d ", ioApicDescriptors.size());
    
    for(std::Vector<LAPICDescriptor*>::Iterator it = localApicDescriptors.begin(); it != localApicDescriptors.end(); ++it)
    {
        LAPICDescriptor* item = *it;
        printf("\n LAPIC: %d %d %d ", item->apicId, item->apicProcessorId, item->flags);
    }
}