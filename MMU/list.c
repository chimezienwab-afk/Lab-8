#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "list.h"

// Check if a process ID exists in the given list
bool list_is_in_by_pid(list_t *l, int pid) {
    node_t *curr = l->head;
    while (curr != NULL) {
        if (curr->blk->pid == pid) {
            return true;
        }
        curr = curr->next;
    }
    return false;
}

// BEST FIT: Insert the memory block in ascending order of block size
void list_add_ascending_by_blocksize(list_t *l, block_t *blk) {
    node_t *new_node = (node_t *)malloc(sizeof(node_t));
    if (new_node == NULL) {
        printf("Error: Memory allocation failed for new node\n");
        exit(1);
    }
    new_node->blk = blk;
    new_node->next = NULL;

    int blk_size = blk->end - blk->start;

    if (l->head == NULL) {
        l->head = new_node;
        return;
    }

    int head_size = l->head->blk->end - l->head->blk->start;
    if (head_size >= blk_size) {
        new_node->next = l->head;
        l->head = new_node;
        return;
    }

    node_t *curr = l->head;
    while (curr->next != NULL) {
        int next_size = curr->next->blk->end - curr->next->blk->start;
        if (next_size >= blk_size) {
            break;
        }
        curr = curr->next;
    }

    new_node->next = curr->next;
    curr->next = new_node;
}

// WORST FIT: Insert the memory block in descending order of block size
void list_add_descending_by_blocksize(list_t *l, block_t *blk) {
    node_t *new_node = (node_t *)malloc(sizeof(node_t));
    if (new_node == NULL) {
        printf("Error: Memory allocation failed for new node\n");
        exit(1);
    }
    new_node->blk = blk;
    new_node->next = NULL;

    int blk_size = blk->end - blk->start;

    if (l->head == NULL) {
        l->head = new_node;
        return;
    }

    int head_size = l->head->blk->end - l->head->blk->start;
    if (head_size <= blk_size) {
        new_node->next = l->head;
        l->head = new_node;
        return;
    }

    node_t *curr = l->head;
    while (curr->next != NULL) {
        int next_size = curr->next->blk->end - curr->next->blk->start;
        if (next_size <= blk_size) {
            break;
        }
        curr = curr->next;
    }

    new_node->next = curr->next;
    curr->next = new_node;
}

// ALLOCATE: Keeps allocated memory strictly in order based on physical address
void list_add_ascending_by_address(list_t *l, block_t *blk) {
    node_t *new_node = (node_t *)malloc(sizeof(node_t));
    if (new_node == NULL) {
        printf("Error: Memory allocation failed for new node\n");
        exit(1);
    }
    new_node->blk = blk;
    new_node->next = NULL;

    if (l->head == NULL) {
        l->head = new_node;
        return;
    }

    if (l->head->blk->start >= blk->start) {
        new_node->next = l->head;
        l->head = new_node;
        return;
    }

    node_t *curr = l->head;
    while (curr->next != NULL && curr->next->blk->start < blk->start) {
        curr = curr->next;
    }

    new_node->next = curr->next;
    curr->next = new_node;
}

// COALESCING: Iterates through the list and merges physically adjacent memory blocks
void list_coalese_nodes(list_t *l) {
    if (l->head == NULL || l->head->next == NULL) {
        return;
    }

    node_t *curr = l->head;
    while (curr != NULL && curr->next != NULL) {
        // If the end of the current block + 1 equals the start of the next (or if perfectly matched)
        if (curr->blk->end + 1 == curr->next->blk->start || curr->blk->end == curr->next->blk->start) {
            // Merge sizes
            curr->blk->end = curr->next->blk->end;

            // Remove the next node
            node_t *to_delete = curr->next;
            curr->next = curr->next->next;

            free(to_delete->blk);
            free(to_delete);
            // Do not advance curr pointer yet, we must check if the newly expanded block
            // is adjacent to the block immediately following it.
        } else {
            curr = curr->next;
        }
    }
}