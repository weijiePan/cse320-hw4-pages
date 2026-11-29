#include <assert.h>
#include <string.h>
#include "vm.h"
    void restore_failures(sf_frame_t *allocated_frames, sf_pa_t *written_ptes, bool did_allocate_root, sf_vm_t *vm){
        for(int i = 0; i < 3; i++){
            if(allocated_frames[i] != -1){
                sf_frame_free(vm, allocated_frames[i]);
            }
            
        }
        for(int i = 0; i < 2; i++){
            if(written_ptes[i] != -1){
                sf_pte_t zero = 0;
                sf_vm_write_pte(vm, written_ptes[i], zero);
            }
        }
        if(did_allocate_root) vm->root_frame = SF_INVALID_FRAME;
    }
    sf_vm_result_t sf_vm_walk(
        sf_vm_t *vm, sf_va_t va, bool allocate, sf_pa_t *out_pte_pa
    )
    {

        /* TODO: Locate the bottom-level PTE slot, optionally creating missing tables.
        * Preserve existing state and release acquired frames if the walk fails.
        * See vm.h and the README for validation and result guarantees.
        */
        
        (void)vm;
        (void)va;
        (void)allocate;
        (void)out_pte_pa;

    //      SF_VM_OK = 0,
    //     SF_VM_PAGE_FAULT,
    //     SF_VM_INVALID_ADDRESS,
    //     SF_VM_PROTECTION_FAULT,
    //     SF_VM_OUT_OF_MEMORY,
    //     SF_VM_ALREADY_MAPPED
        sf_frame_t allocated_frames[3] = {-1, -1, -1};
        sf_pa_t written_spots[2] = {-1, -1};
        size_t allocated = 0;
        size_t written = 0;
        bool did_allocate_root = false;
        if(va < SF_USER_VA_BASE || va >= SF_VA_LIMIT) return SF_VM_INVALID_ADDRESS;
        if(vm->root_frame == SF_INVALID_FRAME){
            if(vm->root_frame == SF_INVALID_FRAME && allocate == false){
                return SF_VM_PAGE_FAULT;
            }else if(vm->root_frame == SF_INVALID_FRAME && allocate == true){
                if(!sf_frame_alloc(vm, &vm->root_frame)) return SF_VM_OUT_OF_MEMORY;
                memset(&(vm->data[vm->root_frame * SF_PAGE_SIZE]), 0, SF_PAGE_SIZE);
                did_allocate_root = true;
                allocated_frames[allocated] = vm->root_frame;
                allocated++; 

            }
        }else if(!sf_frame_allocator_is_allocated(&(vm->frames), vm->root_frame)){
            return SF_VM_INVALID_ADDRESS;
        }
        

        sf_frame_t cur_frame = vm->root_frame;  
        sf_pa_t dist = cur_frame * SF_PAGE_SIZE +  2 * sizeof(sf_pte_t);
        
        for(int i = 2; i >= 0; i--){
            size_t level = sf_va_vpn(va, i);
            dist =  cur_frame * SF_PAGE_SIZE +  level * sizeof(sf_pte_t);
            sf_pte_t pte = sf_vm_read_pte(vm, dist);
            if(i != 0 && !sf_pte_is_present(pte) && allocate == true){
                sf_frame_t new_frame;
                if(!sf_frame_allocator_alloc(&(vm->frames), &new_frame)){
                    restore_failures(allocated_frames, written_spots, did_allocate_root, vm);
                    return SF_VM_OUT_OF_MEMORY;
                }
        
                allocated_frames[allocated] = new_frame;
                allocated++;
                cur_frame = new_frame;
                memset(&(vm->data[new_frame * SF_PAGE_SIZE]), 0, SF_PAGE_SIZE);
                sf_pte_t new_pte = sf_pte_make(new_frame, SF_PTE_V);
                sf_vm_write_pte(vm, dist, new_pte );
                written_spots[written] = dist;
                written++;
                
            }else if(i != 0 && !sf_pte_is_present(pte) && allocate == false){
                return SF_VM_PAGE_FAULT;
            }else if (i != 0){
                if(sf_pte_flags(pte) != SF_PTE_V){
                    restore_failures(allocated_frames, written_spots, did_allocate_root, vm);
                    return SF_VM_INVALID_ADDRESS;
                }
                sf_frame_t next_frame = sf_pte_frame(pte);
                if(next_frame == vm->root_frame || next_frame == cur_frame){
                    restore_failures(allocated_frames, written_spots, did_allocate_root, vm);
                    return SF_VM_INVALID_ADDRESS;
                }
                if(!sf_frame_allocator_is_allocated(&(vm->frames)   , next_frame)){
                    restore_failures(allocated_frames, written_spots, did_allocate_root, vm);
                    return SF_VM_INVALID_ADDRESS;
                }
                cur_frame = sf_pte_frame(pte);
             
            }
            
        }
        *out_pte_pa = dist;
        return SF_VM_OK;


    }

sf_vm_result_t sf_vm_map_page(
    sf_vm_t *vm, sf_va_t va, sf_frame_t frame, uint64_t permissions
)
{
    // TODO: Map an aligned virtual page to an allocated frame with valid permissions.
    (void)vm;
    (void)va;
    (void)frame;
    (void)permissions;
    if(va % SF_PAGE_SIZE || va < SF_USER_VA_BASE || va >= SF_VA_LIMIT){
        return SF_VM_INVALID_ADDRESS;
    }
    sf_vm_result_t result;
    sf_pa_t out_pa; 
    if(!sf_frame_allocator_is_allocated(&(vm->frames), frame)) return SF_VM_INVALID_ADDRESS;
    if(!sf_permissions_valid(permissions)) return SF_VM_PROTECTION_FAULT;
    if((result = sf_vm_walk(vm, va, true, &out_pa)) != SF_VM_OK) return result;
    sf_pte_t pte = sf_vm_read_pte(vm, out_pa);
    if(sf_pte_is_present(pte)){
        return SF_VM_ALREADY_MAPPED;
    }else{
        sf_pte_t new_pte = sf_pte_make(frame, permissions | SF_PTE_V);
        sf_vm_write_pte(vm, out_pa, new_pte);
        return SF_VM_OK;
    }
}


sf_vm_result_t sf_vm_lookup_page(
    sf_vm_t *vm, sf_va_t va, sf_frame_t *out_frame, uint64_t *out_permissions
)
{
    // TODO: Find a valid present leaf and return its frame and permissions.
    // Do not allocate, consult the TLB, or check a particular access kind.
    (void)vm;
    (void)va;
    (void)out_frame;
    (void)out_permissions;
    sf_pa_t out_pa; 
    sf_vm_result_t result;
    if((result = sf_vm_walk(vm, va, false, &out_pa)) != SF_VM_OK) return result;
    sf_pte_t pte = sf_vm_read_pte(vm, out_pa);
    if(sf_pte_is_present(pte)){
        if(!sf_permissions_valid(sf_pte_permissions(pte)) || !sf_frame_allocator_is_allocated(&(vm->frames), sf_pte_frame(pte))){
            return(SF_VM_INVALID_ADDRESS);
        }
        *out_frame = sf_pte_frame(pte);
        *out_permissions = sf_pte_permissions(pte);
        return SF_VM_OK;
    }else{
        return SF_VM_PAGE_FAULT;
    }
   

}

sf_vm_result_t sf_vm_translate(
    sf_vm_t *vm, sf_va_t va, sf_vm_access_t access, sf_pa_t *out_pa
)
{
    // TODO: Translate a virtual address and check the requested access permission.
    (void)vm;
    (void)va;
    (void)access;
    (void)out_pa;
    uint64_t perm_bits = sf_access_permission(access);
    if(perm_bits == 0){
        return SF_VM_INVALID_ADDRESS;
    }
    sf_frame_t out_frame;
    uint64_t out_permissions;
    sf_vm_result_t result = sf_vm_lookup_page(vm, va, &out_frame, &out_permissions);
    if(result != SF_VM_OK) return result;
    switch(access){
        case SF_VM_ACCESS_READ:
            if(out_permissions & SF_PTE_R) {
                *out_pa = out_frame * SF_PAGE_SIZE + sf_va_page_offset(va);
                return SF_VM_OK;
            }
            break;
        case SF_VM_ACCESS_WRITE:
            if(out_permissions & SF_PTE_W) {
                *out_pa = out_frame * SF_PAGE_SIZE + sf_va_page_offset(va);
                return SF_VM_OK;
            }
            break;
        case SF_VM_ACCESS_EXECUTE:
            if(out_permissions & SF_PTE_X){
                *out_pa = out_frame * SF_PAGE_SIZE + sf_va_page_offset(va);
                return SF_VM_OK;
            } 
            break;
    }
    return SF_VM_PROTECTION_FAULT;
}

sf_vm_result_t sf_vm_resolve(
    sf_vm_t *vm, sf_va_t va, sf_vm_access_t access, sf_pa_t *out_pa
)
{
    // TODO: Resolve through the TLB and page table; handle a page fault and retry.
    // Follow vm.h for permission checks, retry limits, and statistics.
    (void)vm;
    (void)va;
    (void)access;
    (void)out_pa;
    if(va < SF_USER_VA_BASE || va >= SF_VA_LIMIT){
        return SF_VM_INVALID_ADDRESS;
    }
    uint64_t perms = sf_access_permission(access);
    if(perms == 0){
        return SF_VM_INVALID_ADDRESS;
    }
    sf_tlb_entry_t ent;
    if(sf_tlb_lookup(&(vm->tlb), va, &ent)){
        vm->stats.tlb_hits++;
        if(!(ent.permissions & perms)){
            return SF_VM_PROTECTION_FAULT;
        }
        *out_pa = (ent.frame * SF_PAGE_SIZE) + sf_va_page_offset(va);
        return SF_VM_OK;
    }
    vm->stats.tlb_misses++;
    sf_frame_t frame;
    uint64_t frame_perms;
    sf_vm_result_t res = sf_vm_lookup_page(vm, va, &frame, &frame_perms);
    if(res == SF_VM_PAGE_FAULT){
        vm->stats.page_faults++;
        sf_vm_result_t res_res = sf_vm_handle_page_fault(vm, va, access);
        if(res_res != SF_VM_OK){
            return res_res;
        }
        res = sf_vm_lookup_page(vm, va, &frame, &frame_perms);
        if(res != SF_VM_OK){
            return res;
        }
    }else if(res != SF_VM_OK){
        return res;
    }
    sf_tlb_insert(&(vm->tlb), va, frame, frame_perms);
    if(!(frame_perms & perms)){
        return SF_VM_PROTECTION_FAULT;
    }
    *out_pa = (frame * SF_PAGE_SIZE) + sf_va_page_offset(va);
    return SF_VM_OK;
}

sf_vm_result_t sf_vm_protect_page(sf_vm_t *vm, sf_va_t va, uint64_t permissions)
    {
        // TODO: Change leaf permissions, preserve its frame and data, and invalidate its TLB entry.
        (void)vm;
        (void)va;
        (void)permissions;  
        sf_vm_result_t result;
        sf_pa_t out_pa;
        uint64_t perm;
        if(!sf_permissions_valid(permissions)){
            return SF_VM_PROTECTION_FAULT;
        }
        if(va % SF_PAGE_SIZE || va < SF_USER_VA_BASE || va >= SF_VA_LIMIT){
            return SF_VM_INVALID_ADDRESS;
        }
        
        if((result  = sf_vm_walk(vm, va, false, &out_pa)) == SF_VM_OK){
          
            permissions = permissions | SF_PTE_V;
            sf_pte_t ent = sf_vm_read_pte(vm, out_pa);
             if(!sf_pte_is_present(ent)){
                return(SF_VM_PAGE_FAULT);
            }
            if(!sf_permissions_valid(sf_pte_permissions(ent))){
                return(SF_VM_INVALID_ADDRESS);
            }
           
            ent = sf_pte_make(sf_pte_frame(ent), permissions);
            sf_vm_write_pte(vm, out_pa, ent);
            sf_tlb_invalidate(&(vm->tlb), va);
            return SF_VM_OK;
        }else{
            return result;
        }
}
bool empty_frame(sf_vm_t *vm, sf_frame_t frame){
    if(frame == SF_INVALID_FRAME) return false;
    sf_pa_t dist = frame * SF_PAGE_SIZE;
    for(int i = 0; i < SF_PT_ENTRIES; i++){
        sf_pte_t test = sf_vm_read_pte(vm, dist);
        if(sf_pte_is_present(test)){
            return false; 
        }
        dist += sizeof(sf_pte_t);
    }
    return true;
    
}
void clear_frame(sf_vm_t *vm, sf_frame_t frame){
    sf_frame_allocator_free(&(vm->frames), frame);
    memset(&(vm->data[frame * SF_PAGE_SIZE]), 0, SF_PAGE_SIZE);
}
void cleanup(sf_vm_t *vm, sf_va_t va){
    size_t level2 = sf_va_vpn(va,2);
    size_t level1 = sf_va_vpn(va,1);
    size_t level0 = sf_va_vpn(va,0);
    sf_frame_t frame2 = vm->root_frame;
    sf_frame_t frame1 = 0;
    sf_frame_t frame0 = 0;
    sf_pte_t  l2p;
    sf_pte_t  l1p;
    sf_pte_t  l0p;
    //clean up 1

    sf_pa_t dist2 =  frame2 * SF_PAGE_SIZE +  level2 * sizeof(sf_pte_t);
    l2p = sf_vm_read_pte(vm, dist2);
    frame1 = sf_pte_frame(l2p);

    sf_pa_t dist1 = frame1 * SF_PAGE_SIZE +  level1 * sizeof(sf_pte_t);
    l1p = sf_vm_read_pte(vm, dist1);
    frame0 = sf_pte_frame(l1p);

    sf_pa_t dist0 = frame0 * SF_PAGE_SIZE +  level0 * sizeof(sf_pte_t);
    l0p = sf_vm_read_pte(vm, dist0);
    //clear entry 0
    l0p = sf_pte_make(sf_pte_frame(l0p), 0x0);
    sf_vm_write_pte(vm, dist0, 0);

    if(empty_frame(vm, frame0)){
        clear_frame(vm, frame0);
         //clear entry 1
        l1p = sf_pte_make(sf_pte_frame(l1p), 0x0);
        sf_vm_write_pte(vm, dist1, 0);
    }
    if(empty_frame(vm, frame1)){
        clear_frame(vm, frame1);
         //clear entry 1
        l2p = sf_pte_make(sf_pte_frame(l2p), 0x0);
        sf_vm_write_pte(vm, dist2, 0);
    }
    if(empty_frame(vm, frame2)){
        vm->root_frame = SF_INVALID_FRAME;
        clear_frame(vm, frame2);
    }

}

sf_vm_result_t sf_vm_unmap_page(sf_vm_t *vm, sf_va_t va, sf_frame_t *out_frame)
{
    // TODO: Remove the leaf, invalidate its TLB entry, and reclaim empty tables.
    // Return the data frame to the caller still allocated.
    (void)vm;
    (void)va;
    (void)out_frame;
    sf_vm_result_t result;
        sf_pa_t out_pa;
        uint64_t perm;
        if(va % SF_PAGE_SIZE || va < SF_USER_VA_BASE || va >= SF_VA_LIMIT){
            return SF_VM_INVALID_ADDRESS;
        }
        
        if((result  = sf_vm_walk(vm, va, false, &out_pa)) == SF_VM_OK){          
            sf_pte_t ent = sf_vm_read_pte(vm, out_pa);
             if(!sf_pte_is_present(ent)){
                return(SF_VM_PAGE_FAULT);
            }
            if(!sf_permissions_valid(sf_pte_permissions(ent))){
                return(SF_VM_INVALID_ADDRESS);
            }
            if(!sf_frame_allocator_is_allocated(&(vm->frames), sf_pte_frame(ent))){
                return(SF_VM_INVALID_ADDRESS);
            }
            *out_frame = sf_pte_frame(ent);
            
            sf_tlb_invalidate(&(vm->tlb), va);
            cleanup(vm,va);
            return SF_VM_OK;
        }else{
            return result;
        }

    return SF_VM_INVALID_ADDRESS;

}

sf_va_t nextv2(sf_va_t va){
    return ((va & ~((1ULL << 30) - 1)) + (1ULL << 30));
}
sf_va_t nextv1(sf_va_t va){
    return ((va & ~((1ULL << 21) - 1)) + (1ULL << 21));
}
bool well_formed_intermediate(sf_vm_t *vm, sf_pte_t pte){
    // Intermediate (levels 2 and 1): the flag bits are exactly SF_PTE_V. The frame it names is allocated, and it is not any table already on the path from the root down to the entry's own table. A cycle, a free frame, an out-of-range frame, a permission bit, or any other flag is SF_VM_INVALID_ADDRESS. Do not follow it.
    
    if(sf_pte_flags(pte) != SF_PTE_V) return false;
    sf_frame_t frame = sf_pte_frame(pte);
    if(frame == vm->root_frame) return false;
    if(!sf_frame_allocator_is_allocated(&(vm->frames), frame)) return false;
    return true;
}
bool well_formed_leaf(sf_vm_t *vm, sf_pte_t pte){
    if(!sf_pte_is_present(pte)) return false;
    if((sf_pte_flags(pte) & ~(SF_PTE_V | SF_PTE_PERMISSIONS))!= 0) return false;
    uint64_t perm = sf_pte_permissions(pte);
    if(!sf_permissions_valid(perm)) return false;
    sf_frame_t frame = sf_pte_frame(pte);
    if(!sf_frame_allocator_is_allocated(&(vm->frames), frame)) return false;
    return true;
}
sf_vm_result_t sf_vm_next_mapped_page(
    sf_vm_t *vm, sf_va_t start, sf_va_t end, sf_va_t *out_va
)
{
    // TODO: Find the lowest mapped page in [start, end), skipping absent branches.
    (void)vm;
    (void)start;
    (void)end;
    (void)out_va;
    if(start % SF_PAGE_SIZE || start < SF_USER_VA_BASE || start >= SF_VA_LIMIT || start > end) return SF_VM_INVALID_ADDRESS;
    if(end % SF_PAGE_SIZE || end < SF_USER_VA_BASE || end > SF_VA_LIMIT) return SF_VM_INVALID_ADDRESS;
    if(vm->root_frame == SF_INVALID_FRAME || start == end){
        return SF_VM_PAGE_FAULT;
    }
    sf_va_t ptr = start;

    sf_frame_t root = vm->root_frame;   
    if(!sf_frame_allocator_is_allocated(&(vm->frames), root)){
        return SF_VM_INVALID_ADDRESS;
    }
    while(ptr < end){
        size_t v2 = sf_va_vpn(ptr, 2);
        sf_pa_t v2_pa = (root * SF_PAGE_SIZE ) + (v2 * sizeof(sf_pte_t));
        sf_pte_t v2_pte = sf_vm_read_pte(vm, v2_pa);
        if(!sf_pte_is_present(v2_pte) ){
            sf_va_t nxt_v2 = nextv2(ptr);
            if(nxt_v2 >= end || nxt_v2 < ptr){
                ptr = end;
            }else{
                ptr = nxt_v2;
            }
            continue;
        }
        if(!well_formed_intermediate(vm,v2_pte)){
            return SF_VM_INVALID_ADDRESS;
        }
        size_t v1 = sf_va_vpn(ptr, 1);
        sf_frame_t frame1 = sf_pte_frame(v2_pte);
        sf_pa_t v1_pa = (frame1 * SF_PAGE_SIZE ) + (v1 * sizeof(sf_pte_t));
        sf_pte_t v1_pte = sf_vm_read_pte(vm, v1_pa);
        if(!sf_pte_is_present(v1_pte) ){
            sf_va_t nxt_v1 = nextv1(ptr);
            if(nxt_v1 >= end || nxt_v1 < ptr){
                ptr = end;
            }else{
                ptr = nxt_v1;
            }
            continue;
        }   
        if(!well_formed_intermediate(vm, v1_pte)){
            return SF_VM_INVALID_ADDRESS;
        }
        size_t v0 = sf_va_vpn(ptr, 0);
        sf_frame_t frame0 = sf_pte_frame(v1_pte);
        sf_pa_t v0_pa = (frame0 * SF_PAGE_SIZE ) + (v0 * sizeof(sf_pte_t));
        sf_pte_t v0_pte = sf_vm_read_pte(vm, v0_pa);
        if(!sf_pte_is_present(v0_pte) ){
            ptr += SF_PAGE_SIZE;
            continue;
        }   
        if(!well_formed_leaf(vm, v0_pte)) return SF_VM_INVALID_ADDRESS;
        *out_va = ptr;
        return SF_VM_OK;
    }

    
    return SF_VM_PAGE_FAULT;   
}
