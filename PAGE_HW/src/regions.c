#include <assert.h>
#include <string.h>

#include "vm.h"

/* TODO return values are placeholders: NULL for no region, false for an
 * unavailable range, and SF_VM_INVALID_ADDRESS for an unsuccessful operation.
 * Implement the full contracts in vm.h, leaving outputs unchanged on failure.
 */

const sf_vm_region_t *sf_vm_find_region(const sf_vm_t *vm, sf_va_t va)
{
    // TODO: Return the reservation containing va, or NULL if none exists.
    (void)vm;
    (void)va;
size_t target = -1;
    bool found = false;
    //find id
    for(int i = 0 ; i < vm->region_count; i++){
        sf_va_t start = vm->regions[i].start;
        sf_va_t end = start + vm->regions[i].pages * SF_PAGE_SIZE;
        if(start <= va && va < end){
            return &vm->regions[i];
        }
    }
    return NULL;
}

bool sf_vm_range_available(sf_vm_t *vm, sf_va_t start, size_t pages)
{
    // TODO: Check range validity and overlap with reservations or present mappings.

    (void)vm;
    (void)start;
    (void)pages;
    
}

sf_vm_result_t sf_vm_alloc(
    sf_vm_t *vm, size_t pages, uint64_t permissions, sf_vm_region_t *out_region
)
{
    // TODO: Reserve the leftmost fitting range and assign a new allocation ID.
    // Do not allocate physical frames.
    (void)vm;
    (void)pages;
    (void)permissions;
    (void)out_region;
    if(pages == 0) return SF_VM_INVALID_ADDRESS;
    sf_va_t max = (SF_VA_LIMIT - SF_USER_VA_BASE)/SF_PAGE_SIZE;
    if(pages > max ) return SF_VM_INVALID_ADDRESS;
    if(!sf_permissions_valid(permissions)) return SF_VM_PROTECTION_FAULT;
    if(vm->region_count >= SF_VM_MAX_REGIONS || vm->next_allocation_id > INT64_MAX){
        return SF_VM_OUT_OF_MEMORY;
    }
    sf_va_t byte_size = (sf_va_t)(pages * SF_PAGE_SIZE);
    sf_va_t ptr = SF_USER_VA_BASE;
    while(ptr < SF_VA_LIMIT && (SF_VA_LIMIT - ptr) >= byte_size){
        bool is_reserved = false;
        for(size_t i = 0; i < vm->region_count; i++){
            sf_va_t start = vm->regions[i].start;
            sf_va_t end = start + vm->regions[i].pages * SF_PAGE_SIZE;
            if((ptr + byte_size) > start && ptr < end){
                ptr = end;
                is_reserved = true;
                break;
            }
          
        }
        if(is_reserved){
            continue;
        }
        sf_va_t next_spot;
        sf_vm_result_t res = sf_vm_next_mapped_page(vm, ptr, ptr + byte_size, &next_spot);
        if(res == SF_VM_INVALID_ADDRESS){
            return SF_VM_INVALID_ADDRESS;
        }
        if(res == SF_VM_OK){
            ptr = next_spot + SF_PAGE_SIZE;
            continue;
        }
        break;
    }
    if( ptr >= SF_VA_LIMIT || (SF_VA_LIMIT - ptr) < byte_size){
        return SF_VM_OUT_OF_MEMORY;
    }
    sf_vm_region_t new_region;
    new_region.id = vm->next_allocation_id;
    new_region.start = ptr;
    new_region.pages = pages;
    new_region.permissions = permissions;
    size_t i = 0;
    while(i < vm->region_count && (vm->regions[i].start) < ptr){
        i++;
    }
    for(size_t j = vm->region_count; j > i; j--){
        vm->regions[j] = vm->regions[j-1];
    }
    vm->regions[i] = new_region;
    vm->region_count++;
    vm->next_allocation_id++;
    *out_region = new_region;
    return SF_VM_OK;
}

sf_vm_result_t sf_vm_protect(
    sf_vm_t *vm, uint64_t allocation_id, uint64_t permissions
)
{
    // TODO: Update the reservation and its resident pages' permissions together.
    // Reject malformed resident entries before making changes.
    (void)vm;
    (void)allocation_id;
    (void)permissions;
    return SF_VM_INVALID_ADDRESS;
}

sf_vm_result_t sf_vm_free(sf_vm_t *vm, uint64_t allocation_id)
{
    // TODO: Free a reservation by ID, including resident data and empty tables.
    // Visit resident mappings without scanning every reserved virtual page.
    (void)vm;
    (void)allocation_id;
    size_t target = -1;
    bool found = false;
    //find id
    for(int i = 0 ; i < vm->region_count; i++){
        if(vm->regions[i].id == allocation_id){
            found = true;
            target = i;
            break;
        }
    }
    if(!found){
        return SF_VM_INVALID_ADDRESS;
    }
    sf_va_t start = vm->regions[target].start;
    sf_va_t end = start + vm->regions[target].pages * SF_PAGE_SIZE;
    
    sf_va_t new_va = start;
    sf_va_t mapped_va;
    sf_vm_result_t res;
    while((res=sf_vm_next_mapped_page(vm, new_va, end, &mapped_va )) == SF_VM_OK){
        new_va = mapped_va + SF_PAGE_SIZE;
    }
    if(res == SF_VM_INVALID_ADDRESS){
        return SF_VM_INVALID_ADDRESS;
    }
    new_va = start;
    while((res=sf_vm_next_mapped_page(vm, new_va, end, &mapped_va )) == SF_VM_OK){
        sf_frame_t frame;
        if(sf_vm_unmap_page(vm,mapped_va, &frame)!=SF_VM_OK){
            return SF_VM_INVALID_ADDRESS;

        }
        sf_frame_free(vm,frame);
        new_va = mapped_va + SF_PAGE_SIZE;
    }
    for(int j = target + 1; j < vm->region_count; j++){
        vm->regions[j - 1] = vm->regions[j]; 
    }
    vm->region_count--;
    
    return SF_VM_OK;
    
}
