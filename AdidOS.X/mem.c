#include "mem.h"
#include "os_config.h"
#include "types.h"
#include <stdio.h>


uint8_t heap_mem[HEAP_SIZE];


void os_heap_init(void)
{
    block_info_t *blk_info = (block_info_t *)heap_mem;

    blk_info->size = HEAP_SIZE - sizeof(block_info_t);
    blk_info->free = 1;
}


void *os_malloc(uint16_t nr_bytes)
{
    uint8_t *heap_ptr   = heap_mem;
    uint8_t *heap_end   = heap_mem + HEAP_SIZE;

    if (nr_bytes == 0)
        return NULL;

    while (heap_ptr + sizeof(block_info_t) <= heap_end) {

        block_info_t *blk_info = (block_info_t *)heap_ptr;

        //fusão de blocos livres
        if (blk_info->free) {
            uint8_t *next_addr = heap_ptr + sizeof(block_info_t) + blk_info->size;

            while (next_addr + sizeof(block_info_t) <= heap_end) {
                block_info_t *next_blk = (block_info_t *)next_addr;

                if (next_blk->free) {
                    blk_info->size += sizeof(block_info_t) + next_blk->size;
                    next_addr = heap_ptr + sizeof(block_info_t) + blk_info->size;
                } else {
                    break;
                }
            }
        }

        //bloco livre e grande o suficiente?
        if (blk_info->free && blk_info->size >= nr_bytes) {

            uint16_t remaining = blk_info->size - nr_bytes;

            //split -> só divide se o sobra > novo cabecalho
            if (remaining > sizeof(block_info_t)) {

                block_info_t *new_blk = (block_info_t *)(heap_ptr + sizeof(block_info_t) + nr_bytes);
                new_blk->size = remaining - sizeof(block_info_t);
                new_blk->free = 1;

                blk_info->size = nr_bytes;
            }

            blk_info->free = 0;

            return heap_ptr + sizeof(block_info_t); //retorna p area de dados
        }

        //avanca
        heap_ptr += sizeof(block_info_t) + blk_info->size;
    }

    return NULL;
}


void os_free(void *address)
{
    if (address == NULL)
        return;

    uint8_t *heap_end = heap_mem + HEAP_SIZE;

    block_info_t *blk = (block_info_t *)((uint8_t *)address - sizeof(block_info_t));

    //endereco esta nos limites?
    if ((uint8_t *)blk < heap_mem || (uint8_t *)blk >= heap_end)
        return;

    blk->free = 1;
}