#include "tokenizer_api.h"
#include "tokenizer_objects/token_buffer.h"
#include "tokenizer_objects/tokenizer.h"

#include <assert.h>
#include <string.h>

typedef struct TFileData
{
    char *str;
    size_t dataSize;
} TFileData;

static TFileData read_file_data(FILE *file)
{
    TFileData result = {NULL, 0};
    if (file == NULL || fseek(file, 0, SEEK_END) != 0)
        return result;

    long length = ftell(file);
    if (length < 0 || fseek(file, 0, SEEK_SET) != 0)
        return result;
    size_t size = (size_t)length;
    char *data = malloc(size + 1);
    if (data == NULL)
        return result;
    if (fread(data, 1, size, file) != size || memchr(data, '\0', size) != NULL)
    {
        free(data);
        return result;
    }
    data[size] = '\0';
    result.str = data;
    result.dataSize = size;
    return result;
}

static size_t bounded_string_length(const char *s, size_t maxlen)
{
    size_t i = 0;
    while (i < maxlen && s[i] != '\0')
        i++;
    return i;
}

TTokenizer *tokenizer_from_file_data(FILE *file)
{
    TFileData fileData = read_file_data(file);
    if (fileData.str == NULL)
        return NULL;

    TTokenBuffer *tokBuffer = get_token_buf();
    if (tokBuffer == NULL)
    {
        free(fileData.str);
        return NULL;
    }

    TTokenizer *tokenizer = (TTokenizer *)malloc(sizeof(TTokenizer));
    if (tokenizer == NULL)
    {
        delete_token_buf(tokBuffer);
        free(fileData.str);
        return NULL;
    }

    tokenizer->data = fileData.str;
    tokenizer->start = fileData.str;
    tokenizer->cur = fileData.str;
    tokenizer->curLine = fileData.str;
    tokenizer->lineno = 0;
    tokenizer->end = fileData.str + fileData.dataSize;

    tokenizer->state = NEW_LINE_STATE;
    tokenizer->newIndent = 0;
    tokenizer->curIndent = 0;

    tokenizer->curBufPos = 0;
    tokenizer->tokensBuf = tokBuffer;

    tokenizer->isError = false;
    tokenizer->tokError.textMsg = NULL;

    return tokenizer;
}

void delete_tokenizer(TTokenizer *tokenizer)
{
    if (tokenizer == NULL)
        return;
    delete_token_buf(tokenizer->tokensBuf);
    free(tokenizer->data);
    free(tokenizer);
}

bool is_tokenizer_error(TTokenizer *tokenizer)
{
    return tokenizer->isError;
}

void pass_tokenizer_error(TTokenizer *tokenizer)
{
    tokenizer->isError = false;
}

TTokenizerError get_tokenizer_error(TTokenizer *tokenizer)
{
    return tokenizer->tokError;
}

char *tokenizer_error_to_str(TTokenizerError error)
{
    if (!error.withPos)
    {
        char *buffer = (char *)malloc((strlen(error.textMsg) + 1) * sizeof(char));
        if (buffer != NULL)
            strcpy(buffer, error.textMsg);
        return buffer;
    }

    char *buffer = (char *)malloc(TOK_ERROR_BUF_SIZE * sizeof(char));
    if (buffer != NULL)
        format_error_with_pos(error.textMsg, error.pos, buffer, TOK_ERROR_BUF_SIZE);
    return buffer;
}

size_t token_strlen(TToken token)
{
    if (token.start == NULL)
        return 0;
    if (token.end <= token.start)
        return 0;
    size_t res = token.end - token.start;
    return res;
}

bool check_token_str(TToken token, const char *str)
{
    size_t tokenLength = token_strlen(token);
    size_t strLength = bounded_string_length(str, tokenLength + 1);
    if (strLength != tokenLength)
        return false;

    return strncmp(token.start, str, strLength) == 0;
}

TToken token_soft_read(TTokenizer *tokenizer)
{
    TToken token;
    if (get_token_from_buf(tokenizer->tokensBuf, &token, tokenizer->curBufPos))
    {
        tokenizer->curBufPos++;
        return token;
    }

    token = read_new_token(tokenizer);
    if (token.type == EOF_TOKEN || token.type == ERROR_TOKEN)
    {
        return token;
    }

    // append only correct tokens
    int r = append_token_to_buf(tokenizer->tokensBuf, token);
    tokenizer->curBufPos++;
    if (!r)
    {
        set_memory_error(tokenizer);
        TToken errorToken = make_error_token(tokenizer);
        return errorToken;
    }
    return token;
}

/**Clear used tokens between left and curBufPos forever */
void flush_used_tokens(TTokenizer *tokenizer)
{
    pop_tokens_from_buf(tokenizer->tokensBuf, tokenizer->curBufPos);
    rewind_tokenizer_pos(tokenizer);
}

int get_tokenizer_pos(TTokenizer *tokenizer)
{
    return tokenizer->curBufPos;
}

void set_tokenizer_pos(TTokenizer *tokenizer, int pos)
{
    assert(0 <= pos && pos <= get_buf_length(tokenizer->tokensBuf));
    tokenizer->curBufPos = pos;
}

int rewind_tokenizer_pos(TTokenizer *tokenizer)
{
    tokenizer->curBufPos = 0;
    return 0;
}
