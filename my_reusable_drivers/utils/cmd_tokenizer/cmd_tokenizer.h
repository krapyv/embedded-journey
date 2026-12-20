#ifndef CMD_TOKENIZER_H
#define CMD_TOKENIZER_H

#include <stdint.h>

typedef enum
{
    CMD_TOKENIZER_OK = 0,
    CMD_TOKENIZER_TOKEN_OVERFLOW
} CMD_Tokenizer_Status;

#ifdef USE_APP_CONFIG
#include "app_config.h"
#endif

#ifndef CMD_LINE_BUFFER
#define CMD_LINE_BUFFER 64U
#endif

CMD_Tokenizer_Status cmd_tokenizer(char *line, char *tokens[], uint8_t capacity, uint8_t *found_tokens);

#endif // CMD_TOKENIZER_H