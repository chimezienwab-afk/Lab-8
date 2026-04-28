#include <stdio.h>
#include <stdlib.h>
#include "list.h"
#include "mmu.h"

void allocate_memory(list_t *freelist, list_t *alloclist, int pid, int blocksize, int policy) {
    node_t *curr = freelist->head;
    node_t *prev = NULL;

    node_t *chosen_node = NULL;
    node_t *chosen_prev = NULL;

    // The free list is already sorted by the designated policy, so the first block
    // we find that satisfies the size requirement is mathematically our best target.
    while (curr != NULL) {
        int current_size = curr->blk->end - curr->blk->start;
        if (current_size >= blocksize) {
            chosen_node = curr;
            chosen_prev = prev;
            break;
        }
        prev = curr;
        curr = curr->next;
    }

    if (chosen_node == NULL) {
        printf("Error: Not Enough Memory\n");
        return;
    }

    // Unlink the chosen block from the freelist
    if (chosen_prev == NULL) {
        freelist->head = chosen_node->next;
    } else {
        chosen_prev->next = chosen_node->next;
    }
    chosen_node->next = NULL;

    // Check for fragmentation: Is the selected block strictly larger than what was requested?
    // Using '>' ensures we do not create fragments of size 0.
    int chosen_size = chosen_node->blk->end - chosen_node->blk->start;
    if (chosen_size > blocksize) {
        // Create the fragment block
        block_t *fragment = (block_t *)malloc(sizeof(block_t));
        if (fragment == NULL) {
            printf("Error: Memory allocation failed for fragment\n");
            exit(1);
        }
        fragment->pid = 0;
        fragment->start = chosen_node->blk->start + blocksize;
        fragment->end = chosen_node->blk->end;

        // Resize the original block that we are going to allocate
        chosen_node->blk->end = fragment->start;

        // Place the fragment back into the freelist based on the allocation policy
        if (policy == 1) {
            list_add_to_back(freelist, fragment);
        } else if (policy == 2) {
            list_add_ascending_by_blocksize(freelist, fragment);
        } else if (policy == 3) {
            list_add_descending_by_blocksize(freelist, fragment);
        }
    }

    // Allocate process info and place into alloclist
    chosen_node->blk->pid = pid;
    list_add_ascending_by_address(alloclist, chosen_node->blk);
    
    // Free the old node container, since list_add wraps the block in a new node
    free(chosen_node);
}

void deallocate_memory(list_t *alloclist, list_t *freelist, int pid, int policy) {
    node_t *curr = alloclist->head;
    node_t *prev = NULL;
    block_t *dealloc_blk = NULL;

    // Search the allocated list for the process
    while (curr != NULL) {
        if (curr->blk->pid == pid) {
            dealloc_blk = curr->blk;
            // Unlink it
            if (prev == NULL) {
                alloclist->head = curr->next;
            } else {
                prev->next = curr->next;
            }
            free(curr); // Free node container
            break;
        }
        prev = curr;
        curr = curr->next;
    }

    if (dealloc_blk == NULL) {
        printf("Error: Can't locate Process ID %d\n", pid);
        return;
    }

    dealloc_blk->pid = 0; // Strip the process ID

    // Return memory block to the freelist based on the active policy
    if (policy == 1) {
        list_add_to_back(freelist, dealloc_blk);
    } else if (policy == 2) {
        list_add_ascending_by_blocksize(freelist, dealloc_blk);
    } else if (policy == 3) {
        list_add_descending_by_blocksize(freelist, dealloc_blk);
    }
}

list_t* coalese_memory(list_t *list) {
    list_t *temp_list = list_alloc(); // Ensure list_alloc() is accessible from your utils or list files
    node_t *curr = list->head;
    node_t *next_node = NULL;
    
    // Iterate, add to temp_list, and free the old node wrappers to prevent leaks
    while (curr != NULL) {
        list_add_ascending_by_address(temp_list, curr->blk);
        next_node = curr->next;
        free(curr); 
        curr = next_node;
    }

    // Merge adjacent nodes in the newly sorted list
    list_coalese_nodes(temp_list);
    
    // Modify the original list in place
    list->head = temp_list->head;
    
    // Free the temporary list container
    free(temp_list); 
    
    return list;
}