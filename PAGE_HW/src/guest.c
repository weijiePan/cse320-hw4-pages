#include <assert.h>
#include <string.h>

#include "vm.h"

/* SF_VM_INVALID_ADDRESS is a TODO failure placeholder.
 * Implement the full contracts in vm.h; failed accesses must not transfer data.
 */

sf_vm_result_t sf_vm_read_word(sf_vm_t *vm, sf_va_t va, sf_word_t *result)
{
    // TODO: Validate the guest virtual address and reservation, resolve, then read.
    // Leave *result unchanged on failure.
    (void)vm;
    (void)va;
    (void)result;
    if(va % 8 != 0 ||va < SF_USER_VA_BASE || va >= SF_VA_LIMIT) return SF_VM_INVALID_ADDRESS;
    sf_vm_region_t *region = sf_vm_find_region(vm,va);
    if(region == NULL) return SF_VM_INVALID_ADDRESS;
    if((region->permissions & SF_PTE_R) == 0) return SF_VM_PROTECTION_FAULT;
    sf_pa_t base;
    sf_vm_result_t res = sf_vm_resolve(vm, va, SF_VM_ACCESS_READ, &base);
    if(res != SF_VM_OK) return res;
    memcpy(result, &vm->data[base], sizeof(sf_word_t));
    return SF_VM_OK;
}

sf_vm_result_t sf_vm_write_word(sf_vm_t *vm, sf_va_t va, sf_word_t value)
{
    // TODO: Validate the guest virtual address and reservation, resolve, then write.
    (void)vm;
    (void)va;
    (void)value;
    if(va % 8 != 0 ||va < SF_USER_VA_BASE || va >= SF_VA_LIMIT) return SF_VM_INVALID_ADDRESS;
    sf_vm_region_t *region = sf_vm_find_region(vm,va);
    if(region == NULL) return SF_VM_INVALID_ADDRESS;
    if((region->permissions & SF_PTE_W) == 0) return SF_VM_PROTECTION_FAULT;
    sf_pa_t base;
    sf_vm_result_t res = sf_vm_resolve(vm, va, SF_VM_ACCESS_WRITE, &base);
    if(res != SF_VM_OK) return res;
    memcpy(&vm->data[base], &value, sizeof(sf_word_t));
    return SF_VM_OK;
}
