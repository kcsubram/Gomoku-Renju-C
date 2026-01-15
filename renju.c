#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "io.h"
#include "error-codes.h"

#define EXECUTABLE_TYPE GAME_RENJU

void print_usage() {
    printf("usage: ./renju [-r <unfinished-match.gmk>] [-o <saved-match.gmk>] [-b <15|17|19>]\n");
    printf("       -r and -b conflicts with each other\n");
    exit(ARGUMENT_ERR);
}

int main(int argc, char *argv[]) {
    game *g = NULL;
    char *input_file = NULL;
    char *output_file = NULL;
    unsigned char board_size = 15;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-r") == 0) {
            if (++i >= argc) print_usage();
            input_file = argv[i];
        } else if (strcmp(argv[i], "-o") == 0) {
            if (++i >= argc) print_usage();
            output_file = argv[i];
        } else if (strcmp(argv[i], "-b") == 0) {
            if (++i >= argc) print_usage();
            board_size = atoi(argv[i]);
            if (board_size != 15 && board_size != 17 && board_size != 19) print_usage();
        } else {
            print_usage();
        }
    }

    if (input_file && board_size != 15) {
        print_usage();
    }

    if (input_file) {
        g = game_import(input_file);
        if (g->type != EXECUTABLE_TYPE) {
            fprintf(stderr, "Error: Incorrect game type in saved game file\n");
            game_delete(g);
            exit(ARGUMENT_ERR);
        }
        game_resume(g);
    } else {
        g = game_create(board_size, EXECUTABLE_TYPE);
        game_loop(g);
    }

    if (output_file) {
        game_export(g, output_file);
    }

    game_delete(g);
    return 0;
}