#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "list.h"
#include "util.h"

/*
   MMU.c — Implements:
   - allocate_memory()
   - deallocate_memory()
   - coalesce free blocks
   - parse operations from input file
   - supports 3 policies:
        1 = FIFO / First Fit
        2 = Best Fit
        3 = Worst Fit
*/

void allocate_memory(list_t *freelist, list_t *alloclist, int pid, int blocksize, int policy);
void deallocate_memory(list_t *alloclist, list_t *freelist, int pid, int policy);
void coalesce_memory(list_t *freelist);


int main(int argc, char *argv[]) {

    if (argc < 3) {
        printf("Usage: ./mmu <inputfile> <-F|-B|-W>\n");
        return 1;
    }

    FILE *fp = fopen(argv[1], "r");
    if (!fp) {
        printf("Error: cannot open file.\n");
        return 1;
    }

    int policy = 1;  // default FIFO
    if (strcmp(argv[2], "-F") == 0) policy = 1;
    else if (strcmp(argv[2], "-B") == 0) policy = 2;
    else if (strcmp(argv[2], "-W") == 0) policy = 3;

    int input[200][2];
    int n = 0;
    int PARTITION_SIZE = 0;

    parse_file(fp, input, &n, &PARTITION_SIZE);
    fclose(fp);

    // Initialize free list with one block of entire memory
    list_t *FREE_LIST = list_alloc();
    list_t *ALLOC_LIST = list_alloc();

    block_t *init = malloc(sizeof(block_t));
    init->pid = 0;
    init->start = 0;
    init->end = PARTITION_SIZE - 1;

    list_add_to_front(FREE_LIST, init);

    printf("=== BEGIN MMU EXECUTION ===\n\n");

    for (int i = 0; i < n; i++) {
        int pid = input[i][0];
        int size = input[i][1];

        if (pid > 0) {
            printf("ALLOCATE pid=%d size=%d\n", pid, size);
            allocate_memory(FREE_LIST, ALLOC_LIST, pid, size, policy);
        }
        else if (pid < 0 && pid != -99999) {
            printf("DEALLOCATE pid=%d\n", abs(pid));
            deallocate_memory(ALLOC_LIST, FREE_LIST, abs(pid), policy);
        }
        else if (pid == -99999) {
            printf("COALESCE REQUESTED\n");
            coalesce_memory(FREE_LIST);
        }

        printf("\nFREE LIST:\n");
        list_print(FREE_LIST);

        printf("ALLOC LIST:\n");
        list_print(ALLOC_LIST);
        printf("\n");
    }

    printf("=== END MMU EXECUTION ===\n");
    return 0;
}



/* ============================================================
   ALLOCATE MEMORY
   ============================================================ */
void allocate_memory(list_t *freelist, list_t *alloclist, int pid, int blocksize, int policy) {

    if (!list_is_in_by_size(freelist, blocksize)) {
        printf("Error: Not Enough Memory\n");
        return;
    }

    int idx = list_get_index_of_by_Size(freelist, blocksize);
    block_t *blk = list_remove_at_index(freelist, idx);

    int orig_end = blk->end;

    blk->pid = pid;
    blk->end = blk->start + blocksize - 1;

    // Insert allocated block sorted by address
    list_add_ascending_by_address(alloclist, blk);

    // If space remains, insert fragment into free list based on policy
    if (blk->end < orig_end) {
        block_t *fragment = malloc(sizeof(block_t));
        fragment->pid = 0;
        fragment->start = blk->end + 1;
        fragment->end = orig_end;

        if (policy == 1)
            list_add_to_back(freelist, fragment);
        else if (policy == 2)
            list_add_ascending_by_blocksize(freelist, fragment);
        else 
            list_add_descending_by_blocksize(freelist, fragment);
    }
}



/* ============================================================
   DEALLOCATE MEMORY
   ============================================================ */
void deallocate_memory(list_t *alloclist, list_t *freelist, int pid, int policy) {

    if (!list_is_in_by_pid(alloclist, pid)) {
        printf("Error: Can't locate Memory Used by PID: %d\n", pid);
        return;
    }

    int idx = list_get_index_of_by_Pid(alloclist, pid);
    block_t *blk = list_remove_at_index(alloclist, idx);

    blk->pid = 0; // free block

    if (policy == 1)
        list_add_to_back(freelist, blk);
    else if (policy == 2)
        list_add_ascending_by_blocksize(freelist, blk);
    else
        list_add_descending_by_blocksize(freelist, blk);
}



/* ============================================================
   COALESCE ADJACENT FREE BLOCKS
   ============================================================ */
void coalesce_memory(list_t *freelist) {

    if (freelist->head == NULL || freelist->head->next == NULL)
        return;

    // Step 1: create sorted temp list by address
    list_t *sorted = list_alloc();

    node_t *cur = freelist->head;
    while (cur != NULL) {
        block_t *copy = malloc(sizeof(block_t));
        copy->pid = 0;
        copy->start = cur->blk->start;
        copy->end = cur->blk->end;

        list_add_ascending_by_address(sorted, copy);
        cur = cur->next;
    }

    // Step 2: apply coalescing
    list_coalese_nodes(sorted);

    // Step 3: replace freelist contents
    list_free(freelist);
    freelist->head = sorted->head;
    free(sorted);
}
