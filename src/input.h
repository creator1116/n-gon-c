/* input.h — port of `input` (index.js). Key bindings resolved by backends:
 * SDL maps W/A/S/D + arrows + Space + mouse; headless scripts these flags.
 */
#ifndef NGON_INPUT_H
#define NGON_INPUT_H
#include <stdbool.h>

typedef struct Input {
    bool up, down, left, right;
    bool fire, field;
} Input;

extern Input input;

#endif
