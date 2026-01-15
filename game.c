#include "game.h"
#include "board.h"
#include "io.h"
#include "error-codes.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>

#define INITIAL_MOVES_CAPACITY 16
#ifndef _NOSLEEP
#define SLEEP_DURATION 1
#else
#define SLEEP_DURATION 0
#endif

game* game_create(unsigned char board_size, unsigned char game_type) {

    // Allocate memory for the game struct
    game* g = (game*)malloc(sizeof(game));
    if (g == NULL) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        exit(NULL_POINTER_ERR);
    }
    // Initialize the board
    g->board = board_create(board_size);
    if (g->board == NULL) {
        free(g);
        fprintf(stderr, "Error: Board creation failed\n");
        exit(NULL_POINTER_ERR);
    }

    // Initialize other fields
    g->type = game_type;
    g->stone = BLACK_STONE;
    g->state = GAME_STATE_PLAYING;
    g->winner = EMPTY_INTERSECTION;

    // Allocate memory for the moves array
    g->moves = (move*)malloc(INITIAL_MOVES_CAPACITY * sizeof(move));
    if (g->moves == NULL) {
        board_delete(g->board);
        free(g);
        fprintf(stderr, "Error: Memory allocation failed\n");
        exit(NULL_POINTER_ERR);
    }

    // Initialize moves_count and moves_capacity
    g->moves_count = 0;
    g->moves_capacity = INITIAL_MOVES_CAPACITY;

    return g;
}

void game_delete(game* g) {
    if (!g) {
        fprintf(stderr, "Error: Null pointer\n");
        exit(NULL_POINTER_ERR);
    }

    board_delete(g->board);

    free(g->moves);

    free(g);
}

bool game_update(game* g) {
    if (g->state != GAME_STATE_PLAYING) {
        prompt_winner(g);
        return false;
    }

    char input[10];
    unsigned char x, y;

    while (true) {
        printf("%s stone's turn, please enter a move: ", (g->stone == BLACK_STONE) ? "Black" : "White");

        if (fgets(input, sizeof(input), stdin) == NULL) {
            printf("The game is stopped.\n");
            g->state = GAME_STATE_STOPPED;
            return false;
        }

        // Remove newline character from input
        size_t len = strlen(input);
        if (len > 0 && input[len - 1] == '\n') {
            input[len - 1] = '\0';
        }

        if (strlen(input) < 2 || strlen(input) > 3) {
            printf("The coordinate you entered is invalid, please try again.\n");
            continue;
        }

        char col = toupper(input[0]);
        if (col < 'A' || col >= 'A' + g->board->size) {
            printf("The coordinate you entered is invalid, please try again.\n");
            continue;
        }

        if (!isdigit(input[1]) || (strlen(input) == 3 && !isdigit(input[2]))) {
            printf("The coordinate you entered is invalid, please try again.\n");
            continue;
        }

        if (sscanf(input, "%c%hhu", &x, &y) == 2) {
            x = toupper(x) - 'A';
            y -= 1;
            if (x >= g->board->size || y >= g->board->size) {
                printf("The coordinate you entered is invalid, please try again.\n");
                continue;
            }

            if (!is_intersection_occupied(g, x, y)) {
                if (game_place_stone(g, x, y)) {
                    return true;
                }
                printf("There is already a stone at the coordinate you entered, please try again.\n");
            } else {
                printf("The coordinate you entered is invalid, please try again.\n");
            }
        } else {
            printf("The coordinate you entered is invalid, please try again.\n");
        }
    }
}

void game_loop(game* g) {

    bool update_success = true;
    while (update_success) {
        board_print(g->board, true);
        update_success = game_update(g);
    }
}

void game_resume(game* g) {
    if (g->state != GAME_STATE_STOPPED) {
        fprintf(stderr, "Error: Cannot resume a game that is not stopped.\n");
        exit(RESUME_ERR);
    }

    g->state = GAME_STATE_PLAYING;

    game_loop(g);
}


void game_replay(game* g) {
    
    game *replay_instance = game_create(g->board->size, g->type);

    int total_moves = g->moves_count;
    for (int i = 0; i < total_moves; i++) {
        game_place_stone(replay_instance, g->moves[i].x, g->moves[i].y);
        board_print(replay_instance->board, true);
        printf("Moves:\n");

        for (int j = 0; j <= i; j++) {
            move current_move = g->moves[j];
            char coord[4];
            board_formal_coord(replay_instance->board, current_move.x, current_move.y, coord);
            if (current_move.stone == BLACK_STONE) {
                printf("Black:%4s  ", coord);
            } else if (current_move.stone == WHITE_STONE) {
                printf("White: %s\n", coord);
            }
            if (j == total_moves - 1 && current_move.stone != WHITE_STONE) {
                printf("\n");
            }
        }
        sleep(0.1);
    }
}


bool game_place_stone(game* g, unsigned char x, unsigned char y) {
    if (is_intersection_occupied(g, x, y)) {
        printf("There is already a stone at the coordinate you entered, please try again.\n");
        return false;
    }
    if (g->type == GAME_RENJU && g->stone == BLACK_STONE) {

        if (check_open_fours(g, x, y)) {
            printf("Game concluded, black made a forbidden move, white won.\n");
            g->state = GAME_STATE_FINISHED;
            g->winner = WHITE_STONE;
            return true;
        }
        if (check_overline(g, x, y)) {
            printf("Game concluded, black made a forbidden move, white won.\n");
            g->state = GAME_STATE_FINISHED;
            g->winner = WHITE_STONE;
            return true;
        }
    }

    save_move(g, x, y);
    if (check_winning_condition(g, x, y)) {
        g->state = GAME_STATE_FINISHED;
        g->winner = g->stone;
        return true;
    } else if (check_draw_condition(g)) {
        g->state = GAME_STATE_FINISHED;
        printf("Game concluded, the board is full, draw.\n");
        return true;
    } else {
        toggle_player(g);
    }
    return true;
}

// Helper function implementations
bool is_intersection_occupied(game* g, unsigned char x, unsigned char y) {
    return board_get(g->board, x, y) != EMPTY_INTERSECTION;
}

bool check_winning_condition(game* g, unsigned char x, unsigned char y) {
    int directions[4][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
    int size = g->board->size;
    unsigned char stone = g->stone;

    for (int i = 0; i < 4; i++) {
        int count = 1;
        for (int j = 1; j < 5; j++) {
            int nx = x + j * directions[i][0];
            int ny = y + j * directions[i][1];
            if (nx >= 0 && nx < size && ny >= 0 && ny < size && board_get(g->board, nx, ny) == stone) {
                count++;
            } else {
                break;
            }
        }
        for (int j = 1; j < 5; j++) {
            int nx = x - j * directions[i][0];
            int ny = y - j * directions[i][1];
            if (nx >= 0 && nx < size && ny >= 0 && ny < size && board_get(g->board, nx, ny) == stone) {
                count++;
            } else {
                break;
            }
        }
        if (count >= 5) {
            return true;
        }
    }
    return false;
}
 
bool check_open_fours(game* g, unsigned char x, unsigned char y) {
    unsigned char stone = g->stone;
    int directions[4][2] = { {1, 0}, {0, 1}, {1, 1}, {1, -1} };

    for (int i = 0; i < 4; i++) {
        int count = 1;
        bool open = false;
        for (int j = 1; j < 4; j++) {
            int nx = x + j * directions[i][0];
            int ny = y + j * directions[i][1];
            if (nx < 0 || nx >= g->board->size || ny < 0 || ny >= g->board->size || board_get(g->board, nx, ny) != stone) {
                break;
            }
            count++;
        }
        if (count == 4) {
            int nx = x + 4 * directions[i][0];
            int ny = y + 4 * directions[i][1];
            if (nx >= 0 && nx < g->board->size && ny >= 0 && ny < g->board->size && board_get(g->board, nx, ny) == EMPTY_INTERSECTION) {
                open = true;
            }
        }
        if (count == 4 && open) {
            return true;
        }
    }
    return false;
}

bool check_overline(game* g, unsigned char x, unsigned char y) {
    int directions[4][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
    int size = g->board->size;
    unsigned char stone = g->stone;

    for (int i = 0; i < 4; i++) {
        int count = 1;
        for (int j = 1; j < 6; j++) {
            int nx = x + j * directions[i][0];
            int ny = y + j * directions[i][1];
            if (nx >= 0 && nx < size && ny >= 0 && ny < size && board_get(g->board, nx, ny) == stone) {
                count++;
            } else {
                break;
            }
        }
        for (int j = 1; j < 6; j++) {
            int nx = x - j * directions[i][0];
            int ny = y - j * directions[i][1];
            if (nx >= 0 && nx < size && ny >= 0 && ny < size && board_get(g->board, nx, ny) == stone) {
                count++;
            } else {
                break;
            }
        }
        if (count >= 6) {
            return true;
        }
    }

    return false;
}
bool check_draw_condition(game* g) {
    return board_is_full(g->board);
}

void prompt_winner(game* g) {
    if (g->stone == BLACK_STONE) {
        printf("Game concluded, black won.\n");
    } else {
        printf("Game concluded, white won.\n");
    }
}

void save_move(game* g, unsigned char x, unsigned char y) {
    if (g->moves_count == g->moves_capacity) {
        reallocate_moves(g);
    }
    move m = {x, y, g->stone};
    g->moves[g->moves_count++] = m;
    board_set(g->board, x, y, g->stone);
}

void reallocate_moves(game* g) {
    g->moves_capacity *= 2;
    g->moves = realloc(g->moves, g->moves_capacity * sizeof(move));
    if (!g->moves) {
        perror("Failed to reallocate memory for moves");
        exit(EXIT_FAILURE);
    }
}

void toggle_player(game* g) {
    g->stone = (g->stone == BLACK_STONE) ? WHITE_STONE : BLACK_STONE;
}