#include "pte.h"

/* Extract the 9-bit VPN index for the given page table level (0, 1, or 2)
 * from a virtual address.
 * See pte.h for geometry constants and README for VA layout.
 */
size_t sf_va_vpn(sf_va_t va, unsigned level)
{
    (void)va;
    (void)level;
    //which bit has which level?
    //levels(upper to lower) 
    //entry 2:1gb, 2^39/1gb = 2^9,512 level 2, bit 38-30
    //entry 1:2MB, 2^30/2^20 = 2^10, 1024 level 1 bit 29-21
    //entry 0:4kb, 2^20/2^12 = 2^8, 256 level 0 bit bit 20-12
    //exclude address 0

    unsigned int result = 0;
    switch(level){
        case 2:
            result = (va >> 30) & 0x1FF;
            break;
        case 1:
            result = (va >> 21) & 0x1FF;
            break;
        case 0:
            result = (va >> 12) & 0x1FF;
            break;
    }
    return result;
}

/* Return the byte offset within a page (low 12 bits of the virtual address). */
sf_va_t sf_va_page_offset(sf_va_t va)
{
    (void)va;
    return va & 0xFFF;
}

/* Return the page-aligned base address by clearing the page offset bits. */
sf_va_t sf_va_page_base(sf_va_t va)
{
    (void)va;
    return va & (~0xFFFull);
}

/* Return the size of virtual address space covered by one entry at the given
 * level (4 KiB at level 0, 2 MiB at level 1, 1 GiB at level 2).
 */
sf_va_t sf_va_level_span(unsigned level)
{
    (void)level;
    switch(level){
        case 0:
            return 2 << 11 ;
            break;
        case 1:
            return 2 << 20;
            break;
        case 2:
            return 2 << 29;
            break;
    }
    return 0;
}

/* Compute the byte offset in vm->data of a PTE within a page table frame.
 * Each frame is SF_PAGE_SIZE bytes. Each PTE is sizeof(sf_pte_t) bytes.
 */
sf_pa_t sf_pte_address(sf_frame_t table, size_t index)
{
    return (sf_pa_t)table * SF_PAGE_SIZE + (sf_pa_t)index * sizeof(sf_pte_t);
}

/* Pack a frame number and flags into an sf_pte_t per the layout in pte.h. */
sf_pte_t sf_pte_make(sf_frame_t frame, uint64_t flags)
{
    (void)frame;
    (void)flags;
    sf_pte_t entry = (frame << SF_PTE_FRAME_SHIFT) | flags;
    return entry;
}

/* Extract the frame number from a PTE per the layout in pte.h. */
sf_frame_t sf_pte_frame(sf_pte_t pte)
{
    (void)pte;
    sf_pte_t val = pte >> SF_PTE_FRAME_SHIFT;
    return val;
}

/* Extract the flag bits (lower SF_PTE_FRAME_SHIFT bits) from a PTE. */
uint64_t sf_pte_flags(sf_pte_t pte)
{
    (void)pte;
    uint64_t mask = ~((~0x0ULL)<<SF_PTE_FRAME_SHIFT);
    return pte & mask;
}

/* Extract only the R/W/X permission bits from a PTE (does not include V bit). */
uint64_t sf_pte_permissions(sf_pte_t pte)
{
    (void)pte;
    return pte & SF_PTE_PERMISSIONS;
}

/* Return true if the PTE has the Valid bit (SF_PTE_V) set. */
bool sf_pte_is_present(sf_pte_t pte)
{
    (void)pte;
    return (pte & 0x1) == 0x1;
}

/* Validate a permission bitset:
 * 1. Must be non-zero (at least one of R/W/X)
 * 2. Must not contain bits outside R/W/X
 * 3. If W is set, R must also be set (W requires R)
 */
bool sf_permissions_valid(uint64_t permissions)
{
    (void)permissions;
    //non-zero
    if((permissions & SF_PTE_PERMISSIONS) == 0) return false;
    //requires both R and W
    if((permissions &  SF_PTE_W ) > 0){
        if((permissions & (SF_PTE_R | SF_PTE_W)) != 6){
                        return false;
        }
    }
    //If W is set R must also be set
    //no bit outside R/W/X
    if((permissions & ~SF_PTE_PERMISSIONS) > 0)
        return false;
    return true;
}

/* Map the access enum to the corresponding permission bit (R/W/X).
 * Invalid access kind returns 0.
 */
uint64_t sf_access_permission(sf_vm_access_t access)
{

// typedef enum {
//     SF_VM_ACCESS_READ,
//     SF_VM_ACCESS_WRITE,
//     SF_VM_ACCESS_EXECUTE
// } sf_vm_access_t;
    uint64_t permissions;
    switch(access){
        case SF_VM_ACCESS_READ:
            permissions = SF_PTE_R;
            break;
        case SF_VM_ACCESS_WRITE:
            permissions = SF_PTE_W;
            break;
        case SF_VM_ACCESS_EXECUTE:
            permissions = SF_PTE_X;
            break;
        default:
            return 0;
    }
    return permissions;
}
