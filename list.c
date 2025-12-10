// list/list.c

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "list.h"

/* Allocate a new empty list */
list_t* list_alloc() {
    list_t* l = malloc(sizeof(list_t));
    l->head = NULL;
    return l;
}

/* Allocate a new node */
node_t* node_alloc(block_t *blk) {
    node_t *node = malloc(sizeof(node_t));
    node->blk = blk;
    node->next = NULL;
    return node;
}

/* Free all nodes and blocks in list */
void list_free(list_t *l) {
    node_t *current = l->head;
    while (current != NULL) {
        node_t *tmp = current;
        current = current->next;
        free(tmp->blk);
        free(tmp);
    }
    free(l);
}

void list_print(list_t *l) {
    node_t *cur = l->head;
    while(cur != NULL){
        int size = (cur->blk->end - cur->blk->start) + 1;
        printf("[pid:%d start:%d end:%d size:%d] -> ", 
            cur->blk->pid, cur->blk->start, cur->blk->end, size);
        cur = cur->next;
    }
    printf("NULL\n");
}

int list_length(list_t *l) {
    int count = 0;
    node_t *cur = l->head;
    while (cur != NULL) {
        count++;
        cur = cur->next;
    }
    return count;
}

/************ ADD FUNCTIONS ************/

void list_add_to_front(list_t *l, block_t *blk){
    node_t *node = node_alloc(blk);
    node->next = l->head;
    l->head = node;
}

void list_add_to_back(list_t *l, block_t *blk){
    node_t *node = node_alloc(blk);

    if (l->head == NULL) {
        l->head = node;
        return;
    }

    node_t *cur = l->head;
    while(cur->next != NULL){
        cur = cur->next;
    }
    cur->next = node;
}

void list_add_at_index(list_t *l, block_t *blk, int index){
    if(index <= 0){
        list_add_to_front(l, blk);
        return;
    }

    node_t *cur = l->head;
    int i = 0;
    while(cur != NULL && i < index - 1){
        cur = cur->next;
        i++;
    }
    if (cur == NULL){
        list_add_to_back(l, blk);
        return;
    }

    node_t *node = node_alloc(blk);
    node->next = cur->next;
    cur->next = node;
}

/********* REQUIRED IMPLEMENTED FUNCTIONS *********/

/* Insert in ascending order by address (start) */
void list_add_ascending_by_address(list_t *l, block_t *newblk){
    node_t *node = node_alloc(newblk);

    if(l->head == NULL){
        l->head = node;
        return;
    }

    if(newblk->start < l->head->blk->start){
        node->next = l->head;
        l->head = node;
        return;
    }

    node_t *cur = l->head;
    while(cur->next != NULL && cur->next->blk->start <= newblk->start){
        cur = cur->next;
    }

    node->next = cur->next;
    cur->next = node;
}

/* Insert ascending by block size */
void list_add_ascending_by_blocksize(list_t *l, block_t *newblk){
    int new_size = (newblk->end - newblk->start) + 1;
    node_t *node = node_alloc(newblk);

    if (l->head == NULL){
        l->head = node;
        return;
    }

    int head_size = (l->head->blk->end - l->head->blk->start) + 1;
    if (new_size <= head_size){
        node->next = l->head;
        l->head = node;
        return;
    }

    node_t *cur = l->head;
    while(cur->next != NULL){
        int next_size = (cur->next->blk->end - cur->next->blk->start) + 1;
        if (new_size <= next_size) break;
        cur = cur->next;
    }

    node->next = cur->next;
    cur->next = node;
}

/* Insert descending by block size */
void list_add_descending_by_blocksize(list_t *l, block_t *newblk){
    int new_size = (newblk->end - newblk->start) + 1;
    node_t *node = node_alloc(newblk);

    if (l->head == NULL){
        l->head = node;
        return;
    }

    int head_size = (l->head->blk->end - l->head->blk->start) + 1;
    if (new_size >= head_size){
        node->next = l->head;
        l->head = node;
        return;
    }

    node_t *cur = l->head;
    while(cur->next != NULL){
        int next_size = (cur->next->blk->end - cur->next->blk->start) + 1;
        if (new_size >= next_size) break;
        cur = cur->next;
    }

    node->next = cur->next;
    cur->next = node;
}

block_t* list_remove_from_front(list_t *l){
    if(l->head == NULL) return NULL;
    node_t *node = l->head;
    l->head = node->next;

    block_t *blk = node->blk;
    free(node);
    return blk;
}

block_t* list_remove_from_back(list_t *l){
    if(l->head == NULL) return NULL;

    if(l->head->next == NULL){
        block_t *blk = l->head->blk;
        free(l->head);
        l->head = NULL;
        return blk;
    }

    node_t *cur = l->head;
    while(cur->next->next != NULL){
        cur = cur->next;
    }

    node_t *last = cur->next;
    block_t *blk = last->blk;

    cur->next = NULL;
    free(last);
    return blk;
}

block_t* list_remove_at_index(list_t *l, int index){
    if (index <= 0){
        return list_remove_from_front(l);
    }

    node_t *cur = l->head;
    int i = 0;

    while(cur != NULL && i < index - 1){
        cur = cur->next;
        i++;
    }
    if(cur == NULL || cur->next == NULL){
        return list_remove_from_back(l);
    }

    node_t *tmp = cur->next;
    block_t *blk = tmp->blk;

    cur->next = tmp->next;
    free(tmp);
    return blk;
}

/******** SEARCH FUNCTIONS *******/

bool list_is_in(list_t *l, block_t *blk){
    node_t *cur = l->head;
    while(cur != NULL){
        if (compareBlks(cur->blk, blk)){
            return true;
        }
        cur = cur->next;
    }
    return false;
}

bool compareBlks(block_t *a, block_t *b){
    return (a->start == b->start && a->end == b->end);
}

bool comparePid(int pid, block_t *b){
    return (pid == b->pid);
}

/* Check if any block has pid */
bool list_is_in_by_pid(list_t *l, int pid){
    node_t *cur = l->head;
    while(cur != NULL){
        if(cur->blk->pid == pid){
            return true;
        }
        cur = cur->next;
    }
    return false;
}

/* Returns true if any free block has enough size */
bool list_is_in_by_size(list_t *l, int size){
    node_t *cur = l->head;
    while(cur != NULL){
        int blk_size = (cur->blk->end - cur->blk->start) + 1;
        if (blk_size >= size) return true;
        cur = cur->next;
    }
    return false;
}

block_t* list_get_elem_at(list_t *l, int index){
    int i = 0;
    node_t *cur = l->head;

    while(cur != NULL){
        if(i == index){
            return cur->blk;
        }
        i++;
        cur = cur->next;
    }

    return NULL;
}

int list_get_index_of(list_t *l, block_t *blk){
    int i = 0;
    node_t *cur = l->head;
    while(cur != NULL){
        if(compareBlks(cur->blk, blk)) return i;
        cur = cur->next;
        i++;
    }
    return -1;
}

/* Find index of first block with size >= Size */
int list_get_index_of_by_Size(list_t *l, int Size){
    int i = 0;
    node_t *cur = l->head;
    while(cur != NULL){
        int blk_size = (cur->blk->end - cur->blk->start) + 1;
        if(blk_size >= Size) return i;
        cur = cur->next;
        i++;
    }
    return -1;
}

/* Find index of block with pid */
int list_get_index_of_by_Pid(list_t *l, int pid){
    int i = 0;
    node_t *cur = l->head;
    while(cur != NULL){
        if(cur->blk->pid == pid) return i;
        cur = cur->next;
        i++;
    }
    return -1;
}

block_t* list_get_from_front(list_t *l){
    if(l->head == NULL) return NULL;
    return l->head->blk;
}

/*********** COALESCE **********/

void list_coalese_nodes(list_t *l){
    if(l->head == NULL || l->head->next == NULL) return;

    node_t *prev = l->head;
    node_t *cur = prev->next;

    while(cur != NULL){
        if(prev->blk->end + 1 == cur->blk->start){
            prev->blk->end = cur->blk->end;

            node_t *tmp = cur;
            prev->next = cur->next;

            free(tmp->blk);
            free(tmp);

            cur = prev->next;
        }
        else{
            prev = cur;
            cur = cur->next;
        }
    }
}
