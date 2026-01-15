#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "error-codes.h"
#include "board.h"
#define MAGIC_NUMBER "GA"
#define MAX_LINE_LENGTH 256

game* game_import(const char* path) {
    FILE* file = fopen(path, "r");
    if (!file) {
        fprintf(stderr, "Error: Unable to open file %s\n", path);
        exit(FILE_INPUT_ERR);
    }

    char line[MAX_LINE_LENGTH];
    game* g = malloc(sizeof(game));
    if (!g) {
        perror("Failed to allocate memory for game struct");
        fclose(file);
        exit(EXIT_FAILURE);
    }

    // Read magic number
    if (!fgets(line, sizeof(line), file) || strncmp(line, MAGIC_NUMBER, 2) != 0) {
        fprintf(stderr, "Error: Invalid magic number in file %s\n", path);
        fclose(file);
        free(g);
        exit(FILE_INPUT_ERR);
    }

    // Read board size
    if (!fgets(line, sizeof(line), file) || (g->board = board_create((unsigned char)atoi(line))) == NULL) {
        fprintf(stderr, "Error: Invalid board size in file %s\n", path);
        fclose(file);
        free(g);
        exit(FILE_INPUT_ERR);
    }

    // Read game type
    if (!fgets(line, sizeof(line), file)) {
        fprintf(stderr, "Error: Missing game type in file %s\n", path);
        fclose(file);
        game_delete(g);
        exit(FILE_INPUT_ERR);
    }
    g->type = (unsigned char)atoi(line);

    // Read game state
    if (!fgets(line, sizeof(line), file)) {
        fprintf(stderr, "Error: Missing game state in file %s\n", path);
        fclose(file);
        game_delete(g);
        exit(FILE_INPUT_ERR);
    }
    g->state = (unsigned char)atoi(line);

    // Read game winner
    if (!fgets(line, sizeof(line), file)) {
        fprintf(stderr, "Error: Missing game winner in file %s\n", path);
        fclose(file);
        game_delete(g);
        exit(FILE_INPUT_ERR);
    }
    g->winner = (unsigned char)atoi(line);

    // Initialize moves array
    g->moves_capacity = 16;
    g->moves_count = 0;
    g->moves = malloc(g->moves_capacity * sizeof(move));
    if (!g->moves) {
        perror("Failed to allocate memory for moves");
        fclose(file);
        game_delete(g);
        exit(EXIT_FAILURE);
    }

    // Read moves
    while (fgets(line, sizeof(line), file)) {
        if (g->moves_count == g->moves_capacity) {
            g->moves_capacity *= 2;
            g->moves = realloc(g->moves, g->moves_capacity * sizeof(move));
            if (!g->moves) {
                perror("Failed to reallocate memory for moves");
                fclose(file);
                game_delete(g);
                exit(EXIT_FAILURE);
            }
        }
        move m;
        m.x = line[0] - 'A';
        m.y = g->board->size - atoi(&line[1]);
        m.stone = (g->moves_count % 2 == 0) ? BLACK_STONE : WHITE_STONE;
        g->moves[g->moves_count++] = m;
        board_set(g->board, m.x, m.y, m.stone);
    }

    fclose(file);
    return g;
}

void game_export(game* g, const char* path) {
    FILE* file = fopen(path, "w");
    if (!file) {
        fprintf(stderr, "Error: Unable to open file %s for writing\n", path);
        exit(FILE_OUTPUT_ERR);
    }

    // Write the magic number
    fprintf(file, "GA\n");

    // Write the board size
    fprintf(file, "%d\n", g->board->size);

    // Write the game type
    fprintf(file, "%d\n", g->type);

    // Write the game state
    fprintf(file, "%d\n", g->state);

    // Write the game winner
    fprintf(file, "%d\n", g->winner);

    // Write the moves
    for (size_t i = 0; i < g->moves_count; i++) {
        char formal_coord[5];
        board_formal_coord(g->board, g->moves[i].x, g->moves[i].y, formal_coord);
        fprintf(file, "%s\n", formal_coord);
    }

    fclose(file);
}

