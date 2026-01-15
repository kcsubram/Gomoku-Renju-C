#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include "board.h"
#include "game.h"
#include "io.h"
#include "error-codes.h"

void print_usage(const char *prog_name) {
    fprintf(stdout, "usage: %s [-r <unfinished-match.gmk>] [-o <saved-match.gmk>] [-b <15|17|19>]\n", prog_name);
    fprintf(stdout, "       -r and -b conflicts with each other\n");
}

int main(int argc, char *argv[]) {
    char *save_path = NULL;
    char *resume_path = NULL;
    unsigned char board_size = 15;

    // Parse command-line arguments
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "-o") == 0) {           
            if (i + 1 < argc) {
                save_path = argv[++i];
            } else {
                print_usage(argv[0]);
                exit(ARGUMENT_ERR);
            }
        } else if (strcmp(argv[i], "-r") == 0) {
            if (i + 1 < argc) {
                resume_path = argv[++i];
            } else {
                print_usage(argv[0]);
                exit(ARGUMENT_ERR);
            }
        } else if (strcmp(argv[i], "-b") == 0) {
            if (i + 1 < argc) {
                int size;
                if (sscanf(argv[++i], "%d", &size) != 1 || (size != 15 && size != 17 && size != 19)) {
                    fprintf(stderr, "Invalid board size. Allowed sizes are 15, 17, and 19.\n");
                    exit(ARGUMENT_ERR);
                }
                board_size = (unsigned char)size;
            } else {
                print_usage(argv[0]);
                exit(ARGUMENT_ERR);
            }
        } else {
            print_usage(argv[0]);
            exit(ARGUMENT_ERR);
        }
    }
 
    if (resume_path && board_size != 15) {
        print_usage(argv[0]);
        exit(ARGUMENT_ERR);
    }

    game *g = NULL;
    if (resume_path) {
        g = game_import(resume_path);
        if (g == NULL) {
            fprintf(stderr, "Failed to load the game from %s\n", resume_path);
            exit(FILE_INPUT_ERR);
        }
        if (g->type != GAME_FREESTYLE) {
            fprintf(stderr, "Loaded game type does not match. Expected freestyle Gomoku.\n");
            exit(RESUME_ERR);
        }
        game_resume(g);
    } else {

        g = game_create(board_size, GAME_FREESTYLE);
        if (g == NULL) {
            fprintf(stderr, "Failed to create a new game.\n");
            exit(BOARD_SIZE_ERR);
        }

        game_loop(g);
    }

    if (save_path) {
        game_export(g, save_path);
    }

    game_delete(g);

    return SUCCESS;
}