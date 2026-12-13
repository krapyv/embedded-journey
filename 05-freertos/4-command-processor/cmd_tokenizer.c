#include <stdint.h>
#include <stdbool.h>
#include "cmd_tokenizer.h"
#include "app_config.h"

CMD_Tokenizer_Status cmd_tokenizer(char *line, char *tokens[], uint8_t capacity, uint8_t *found_tokens)
{
    bool is_tokenization_overflow = false;

    bool prev_was_space = true;

    uint8_t token_count = 0;

    for (uint8_t i = 0; i < CMD_LINE_BUFFER; i++)
    {
        if (line[i] == '\0')
        {
            break;
        }
        if (prev_was_space && line[i] != ' ')
        {
            if (token_count >= capacity)
            {
                is_tokenization_overflow = true;
                break;
            }
            else
            {
                tokens[token_count] = &line[i];
                token_count++;
            }
        }
        prev_was_space = (line[i] == ' ');
        if (prev_was_space)
        {
            line[i] = '\0';
        }
    }

    *found_tokens = token_count;

    if (is_tokenization_overflow)
    {
        return CMD_TOKENIZER_TOKEN_OVERFLOW;
    }

    return CMD_TOKENIZER_OK;
}