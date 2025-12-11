#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include "list.h"
#include "util.h"

/* Convert a string in-place to uppercase */
void TOUPPER(char *arr) {
    for (int i = 0; arr[i] != '\0'; i++) {
        arr[i] = (char)toupper((unsigned char)arr[i]);
    }
}

/* Read input file + policy flag */
void get_input(char *args[], int input[][2], int *n, int *size, int *policy)
{
    FILE *input_file = fopen(args[1], "r");
    if (!input_file) {
        fprintf(stderr, "Error: Invalid filepath\n");
        fflush(stdout);
        exit(0);
    }

    parse_file(input_file, input, n, size);
    fclose(input_file);

    TOUPPER(args[2]);

    if ((strcmp(args[2], "-F") == 0) || (strcmp(args[2], "-FIFO") == 0))
        *policy = 1;      // First-fit (FIFO free list)
    else if ((strcmp(args[2], "-B") == 0) || (strcmp(args[2], "-BESTFIT") == 0))
        *policy = 2;      // Best-fit (ascending by size)
    else if ((strcmp(args[2], "-W") == 0) || (strcmp(args[2], "-WORSTFIT") == 0))
        *policy = 3;      // Worst-fit (descending by size)
    else {
        printf("usage: ./mmu <input file> -{F | B | W }  \n"
               "(F=FIFO | B=BESTFIT | W-WORSTFIT)\n");
        exit(1);
    }
}

/*
 * Core allocator:
 *  - Finds a free block whose size >= blocksize (policy handled by how FREE_LIST is ordered)
 *  - Splits it into:
 *      allocated block (goes to ALLOC_LIST, sorted by address)
 *      optional fragment (back to FREE_LIST according to policy)
 */
void allocate_memory(list_t *freelist, list_t *alloclist,
                     int pid, int blocksize, int policy)
{
    // 1. Quick check: is there any block big enough?
    if (!list_is_in_by_size(freelist, blocksize)) {
        printf("Error: Memory Allocation %d blocks\n", blocksize);
        return;
    }

    // 2. Find the first block in FREE_LIST that can satisfy request
    int idx = list_get_index_of_by_Size(freelist, blocksize);
    if (idx < 0) {
        // Defensive: should not happen if list_is_in_by_size() returned true
        printf("Error: Memory Allocation %d blocks\n", blocksize);
        return;
    }

    block_t *blk = list_remove_at_index(freelist, idx);
    int original_end = blk->end;

    // 3. Mark this block as allocated to pid
    blk->pid = pid;
    // New end is start + requested size - 1 (inclusive addresses)
    blk->end = blk->start + blocksize - 1;

    // 4. Insert allocated block into ALLOC_LIST sorted by address
    list_add_ascending_by_address(alloclist, blk);

    // 5. Handle leftover fragment (if any)
    if (blk->end < original_end) {
        block_t *frag = (block_t *)malloc(sizeof(block_t));
        if (!frag) {
            fprintf(stderr, "Error: malloc failed for fragment\n");
            return;
        }

        frag->pid   = 0;                     // free block
        frag->start = blk->end + 1;          // immediately after allocated area
        frag->end   = original_end;          // up to old end

        // 6. Insert fragment back into FREE_LIST according to policy
        if (policy == 1) {                   // FIRST FIT / FIFO
            list_add_to_back(freelist, frag);
        } else if (policy == 2) {            // BEST FIT
            list_add_ascending_by_blocksize(freelist, frag);
        } else if (policy == 3) {            // WORST FIT
            list_add_descending_by_blocksize(freelist, frag);
        }
    }
}

/*
 * Freeing memory:
 *  - Find the pid in ALLOC_LIST
 *  - Mark block as free (pid=0)
 *  - Reinsert into FREE_LIST according to allocation policy
 */
void deallocate_memory(list_t *alloclist, list_t *freelist,
                       int pid, int policy)
{
    // 1. Confirm that a block with this pid exists
    if (!list_is_in_by_pid(alloclist, pid)) {
        printf("Error: Can't locate Memory Used by PID: %d\n", pid);
        return;
    }

    int idx = list_get_index_of_by_Pid(alloclist, pid);
    if (idx < 0) {
        printf("Error: Can't locate Memory Used by PID: %d\n", pid);
        return;
    }

    // 2. Remove from ALLOC_LIST
    block_t *blk = list_remove_at_index(alloclist, idx);

    // 3. Mark as free
    blk->pid = 0;

    // 4. Add back to FREE_LIST according to policy
    if (policy == 1) {
        list_add_to_back(freelist, blk);                 // FIFO
    } else if (policy == 2) {
        list_add_ascending_by_blocksize(freelist, blk);  // BEST FIT
    } else if (policy == 3) {
        list_add_descending_by_blocksize(freelist, blk); // WORST FIT
    }
}

/* Coalesce helper: sort free list by address, then merge neighbors */
list_t *coalese_memory(list_t *list)
{
    list_t *temp_list = list_alloc();
    block_t *blk;

    // First, rebuild list in ascending address order
    while ((blk = list_remove_from_front(list)) != NULL) {
        list_add_ascending_by_address(temp_list, blk);
    }

    // Merge physically adjacent blocks
    list_coalese_nodes(temp_list);

    return temp_list;
}

/* Printing helper used by the simulator */
void print_list(list_t *list, char *message)
{
    node_t *current = list->head;
    block_t *blk;
    int i = 0;

    printf("%s:\n", message);

    while (current != NULL) {
        blk = current->blk;
        printf("Block %d:\t START: %d\t END: %d", i, blk->start, blk->end);

        if (blk->pid != 0)
            printf("\t PID: %d\n", blk->pid);
        else
            printf("\n");

        current = current->next;
        i += 1;
    }
}

/* DO NOT MODIFY */
int main(int argc, char *argv[])
{
    int PARTITION_SIZE, inputdata[200][2], N = 0, Memory_Mgt_Policy;

    list_t *FREE_LIST = list_alloc();   // list that holds all free blocks (PID is always zero)
    list_t *ALLOC_LIST = list_alloc();  // list that holds all allocated blocks
    int i;

    if (argc != 3) {
        printf("usage: ./mmu <input file> -{F | B | W }  \n"
               "(F=FIFO | B=BESTFIT | W-WORSTFIT)\n");
        exit(1);
    }

    get_input(argv, inputdata, &N, &PARTITION_SIZE, &Memory_Mgt_Policy);

    // Allocate the initial single big free partition
    block_t *partition = malloc(sizeof(block_t));   // meta-data for whole region
    partition->pid   = 0;
    partition->start = 0;
    partition->end   = PARTITION_SIZE + partition->start - 1;

    list_add_to_front(FREE_LIST, partition);        // add partition to free list

    // Process each input command and simulate the chosen memory policy
    for (i = 0; i < N; i++) {
        printf("************************\n");
        if (inputdata[i][0] != -99999 && inputdata[i][0] > 0) {
            printf("ALLOCATE: %d FROM PID: %d\n",
                   inputdata[i][1], inputdata[i][0]);
            allocate_memory(FREE_LIST, ALLOC_LIST,
                            inputdata[i][0], inputdata[i][1], Memory_Mgt_Policy);
        } else if (inputdata[i][0] != -99999 && inputdata[i][0] < 0) {
            printf("DEALLOCATE MEM: PID %d\n", abs(inputdata[i][0]));
            deallocate_memory(ALLOC_LIST, FREE_LIST,
                              abs(inputdata[i][0]), Memory_Mgt_Policy);
        } else {
            printf("COALESCE/COMPACT\n");
            FREE_LIST = coalese_memory(FREE_LIST);
        }

        printf("************************\n");
        print_list(FREE_LIST, "Free Memory");
        print_list(ALLOC_LIST, "\nAllocated Memory");
        printf("\n\n");
    }

    list_free(FREE_LIST);
    list_free(ALLOC_LIST);

    return 0;
}