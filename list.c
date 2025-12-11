// list/list.c
//
// Complete linked list implementation for the MMU project
// Updated for correctness, memory safety, and stable list behavior.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "list.h"

/* Create an empty list */
list_t *list_alloc() {
    list_t *l = malloc(sizeof(list_t));
    l->head = NULL;
    return l;
}

/* Create a new node */
node_t *node_alloc(block_t *blk) {
    node_t *n = malloc(sizeof(node_t));
    n->blk = blk;
    n->next = NULL;
    return n;
}

/* Free list AND all nodes + blocks */
void list_free(list_t *l) {
    if (!l) return;

    node_t *curr = l->head;
    while (curr) {
        node_t *next = curr->next;
        if (curr->blk) free(curr->blk);
        free(curr);
        curr = next;
    }

    free(l);
}

/* Print entire list */
void list_print(list_t *l) {
    node_t *curr = l->head;
    block_t *b;

    if (!curr) {
        printf("list is empty\n");
        return;
    }

    while (curr) {
        b = curr->blk;
        printf("PID=%d START:%d END:%d\n", b->pid, b->start, b->end);
        curr = curr->next;
    }
}

int list_length(list_t *l) {
    int count = 0;
    node_t *curr = l->head;
    while (curr) {
        count++;
        curr = curr->next;
    }
    return count;
}

/* Append to back */
void list_add_to_back(list_t *l, block_t *blk) {
    node_t *newNode = node_alloc(blk);

    if (!l->head) {
        l->head = newNode;
        return;
    }

    node_t *curr = l->head;
    while (curr->next) curr = curr->next;
    curr->next = newNode;
}

/* Insert at front */
void list_add_to_front(list_t *l, block_t *blk) {
    node_t *newNode = node_alloc(blk);
    newNode->next = l->head;
    l->head = newNode;
}

/* Insert at index (safe implementation) */
void list_add_at_index(list_t *l, block_t *blk, int index) {
    if (index <= 0 || !l->head) {
        list_add_to_front(l, blk);
        return;
    }

    node_t *newNode = node_alloc(blk);
    node_t *curr = l->head;
    int i = 0;

    while (curr->next && i < index - 1) {
        curr = curr->next;
        i++;
    }

    newNode->next = curr->next;
    curr->next = newNode;
}

/* Insert sorted by start address */
void list_add_ascending_by_address(list_t *l, block_t *blk) {
    node_t *newNode = node_alloc(blk);

    if (!l->head || blk->start < l->head->blk->start) {
        newNode->next = l->head;
        l->head = newNode;
        return;
    }

    node_t *curr = l->head;

    while (curr->next && curr->next->blk->start < blk->start)
        curr = curr->next;

    newNode->next = curr->next;
    curr->next = newNode;
}

/* Insert sorted ASCENDING by block size */
void list_add_ascending_by_blocksize(list_t *l, block_t *blk) {
    node_t *newNode = node_alloc(blk);
    int new_size = (blk->end - blk->start) + 1;

    if (!l->head) {
        l->head = newNode;
        return;
    }

    node_t *curr = l->head;
    node_t *prev = NULL;

    while (curr) {
        int curr_size = (curr->blk->end - curr->blk->start) + 1;
        if (new_size <= curr_size) break;
        prev = curr;
        curr = curr->next;
    }

    if (!prev) {
        newNode->next = l->head;
        l->head = newNode;
    } else {
        prev->next = newNode;
        newNode->next = curr;
    }
}

/* Insert sorted DESCENDING by block size */
void list_add_descending_by_blocksize(list_t *l, block_t *blk) {
    node_t *newNode = node_alloc(blk);
    int new_size = (blk->end - blk->start) + 1;

    if (!l->head) {
        l->head = newNode;
        return;
    }

    node_t *curr = l->head;
    node_t *prev = NULL;

    while (curr) {
        int curr_size = (curr->blk->end - curr->blk->start) + 1;
        if (new_size >= curr_size) break;
        prev = curr;
        curr = curr->next;
    }

    if (!prev) {
        newNode->next = l->head;
        l->head = newNode;
    } else {
        prev->next = newNode;
        newNode->next = curr;
    }
}

/* Merge adjacent blocks in ascending-address list */
void list_coalese_nodes(list_t *l) {
    if (!l->head) return;

    node_t *curr = l->head;
    node_t *next = curr->next;

    while (next) {
        if (curr->blk->end + 1 == next->blk->start) {
            curr->blk->end = next->blk->end;
            curr->next = next->next;
            free(next->blk);
            free(next);
            next = curr->next;
        } else {
            curr = next;
            next = next->next;
        }
    }
}

/* Removes last node */
block_t *list_remove_from_back(list_t *l) {
    if (!l->head) return NULL;

    node_t *curr = l->head;

    if (!curr->next) {
        block_t *b = curr->blk;
        free(curr);
        l->head = NULL;
        return b;
    }

    while (curr->next->next)
        curr = curr->next;

    block_t *b = curr->next->blk;
    free(curr->next);
    curr->next = NULL;
    return b;
}

/* Get front element without removing */
block_t *list_get_from_front(list_t *l) {
    if (!l->head) return NULL;
    return l->head->blk;
}

/* Remove front */
block_t *list_remove_from_front(list_t *l) {
    if (!l->head) return NULL;

    node_t *old = l->head;
    block_t *b = old->blk;

    l->head = old->next;
    free(old);
    return b;
}

/* Remove at index */
block_t *list_remove_at_index(list_t *l, int index) {
    if (index <= 0 || !l->head)
        return list_remove_from_front(l);

    node_t *curr = l->head;
    node_t *prev = NULL;
    int i = 0;

    while (curr && i < index) {
        prev = curr;
        curr = curr->next;
        i++;
    }

    if (!curr) return NULL;

    prev->next = curr->next;
    block_t *b = curr->blk;
    free(curr);
    return b;
}

/* Helpers for searching */
bool compareBlks(block_t *a, block_t *b) {
    return a->pid == b->pid && a->start == b->start && a->end == b->end;
}

bool compareSize(int size, block_t *b) {
    return size <= ((b->end - b->start) + 1);
}

bool comparePid(int pid, block_t *b) {
    return pid == b->pid;
}

bool list_is_in(list_t *l, block_t *value) {
    node_t *curr = l->head;
    while (curr) {
        if (compareBlks(value, curr->blk)) return true;
        curr = curr->next;
    }
    return false;
}

block_t *list_get_elem_at(list_t *l, int index) {
    int i = 0;
    node_t *curr = l->head;
    while (curr) {
        if (i == index) return curr->blk;
        curr = curr->next;
        i++;
    }
    return NULL;
}

int list_get_index_of(list_t *l, block_t *value) {
    int i = 0;
    node_t *curr = l->head;
    while (curr) {
        if (compareBlks(value, curr->blk)) return i;
        curr = curr->next;
        i++;
    }
    return -1;
}

bool list_is_in_by_size(list_t *l, int Size) {
    node_t *curr = l->head;
    while (curr) {
        if (compareSize(Size, curr->blk)) return true;
        curr = curr->next;
    }
    return false;
}

bool list_is_in_by_pid(list_t *l, int pid) {
    node_t *curr = l->head;
    while (curr) {
        if (comparePid(pid, curr->blk)) return true;
        curr = curr->next;
    }
    return false;
}

int list_get_index_of_by_Size(list_t *l, int Size) {
    int i = 0;
    node_t *curr = l->head;

    while (curr) {
        if (compareSize(Size, curr->blk)) return i;
        curr = curr->next;
        i++;
    }
    return -1;
}

int list_get_index_of_by_Pid(list_t *l, int pid) {
    int i = 0;
    node_t *curr = l->head;

    while (curr) {
        if (comparePid(pid, curr->blk)) return i;
        curr = curr->next;
        i++;
    }
    return -1;
}