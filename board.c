#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include "board.h"
#include "error-codes.h" 

board* board_create(unsigned char size) {
    
    if (size == 0) {
        fprintf(stderr, "Invalid board size\n");
        exit(BOARD_SIZE_ERR);
    }
 
    board* b = (board*)malloc(sizeof(board));
    if (!b) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(EXIT_FAILURE);
    }

    b->size = size;
    b->grid = (unsigned char*)malloc(size * size * sizeof(unsigned char));

    if (!b->grid) {
        free(b);
        fprintf(stderr, "Memory allocation failed\n");
        exit(EXIT_FAILURE);
    }

    int size_int = (int) size;
    for (int i = 0; i < (size_int * size_int); i++) {
        b->grid[i] = EMPTY_INTERSECTION;
    }

    return b;   
}

void board_delete(board* b) {
    if (b == NULL) {
        fprintf(stderr, "Null pointer error\n");
        exit(NULL_POINTER_ERR);
    }

    if (b->grid) {
        free(b->grid);
    }
    free(b);
}

void board_print(board* b, bool in_place) {
    if (in_place) {
        clear();
    }

    for (int y = b->size - 1; y >= 0; y--) {
        printf("%2d ", y + 1);
        for (int x = 0; x < b->size; x++) {
            unsigned char state = board_get(b, x, y);
            if (state == EMPTY_INTERSECTION) {
                printf("+");
            } else if (state == BLACK_STONE) {
                printf("\u25CF"); // Black stone
            } else if (state == WHITE_STONE) {
                printf("\u25CB"); // White stone
            }
            if (x < b->size - 1) {
                printf("-");
            }
        }
        printf("\n");
    }

    printf("  ");
    for (char c = 'A'; c < 'A' + b->size; c++) {
        printf(" %c", c);
    }
    printf("\n");
}

unsigned char board_formal_coord(board* b, unsigned char x, unsigned char y, char* formal_coord) {

    if (x >= b->size || y >= b->size) {
        return COORDINATE_ERR;
    }
    formal_coord[0] = 'A' + x;
    sprintf(&formal_coord[1], "%d", (int) y + 1);
    return SUCCESS;

}

unsigned char board_coord(board* b, const char* formal_coord, unsigned char* x, unsigned char* y) {
    if (strlen(formal_coord) < 2) {
        return FORMAL_COORDINATE_ERR;
    }

    char letter = formal_coord[0];
    if (letter < 'A' || letter >= 'A' + b->size) {
        return FORMAL_COORDINATE_ERR;
    }

    int temp_y;
    if (sscanf(&formal_coord[1], "%d", &temp_y) != 1 || temp_y < 1 || temp_y > b->size) {
        return FORMAL_COORDINATE_ERR;
    }

    *x = letter - 'A';
    *y = temp_y - 1;
    
    return SUCCESS;
}

unsigned char board_get(board* b, unsigned char x, unsigned char y) {

    return b->grid[y * b->size + x];
}

void board_set(board* b, unsigned char x, unsigned char y, unsigned char stone) {
    if (stone != BLACK_STONE && stone != WHITE_STONE) {
        fprintf(stderr, "Error: Invalid stone type\n");
        exit(STONE_TYPE_ERR);
    }
    b->grid[y * b->size + x] = stone;
}

bool board_is_full(board* b) {
    for (int i = 0; i < b->size * b->size; i++) {
        if (b->grid[i] == EMPTY_INTERSECTION) {
            return false;
        }
    }
    return true;
}