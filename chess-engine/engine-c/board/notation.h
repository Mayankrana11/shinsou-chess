#ifndef NOTATION_H
#define NOTATION_H

#include "../utils/types.h"

void moveToUCI(const Move* m, char out[6]);
int parseUCIMove(Position* pos, const char* str, Move* out);

#endif
