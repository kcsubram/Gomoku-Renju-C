#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "board.h"
#include "game.h"
#include "io.h"
#include "error-codes.h"

int main(int argc, char *argv[]) {
    if (argc != 2) {
        exit(ARGUMENT_ERR);
    }
    if(strcmp(argv[0], "./replay") == 0) {
        game *g = game_import(argv[1]);

        if (g == NULL) {
            fprintf(stderr, "Failed to load the game from %s\n", argv[1]);
            exit(FILE_INPUT_ERR);
        }

        game_replay(g);

        return SUCCESS;
    }

}