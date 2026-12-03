#include "../syntax_errors.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void print_error_line(const char *errLine, const char *end)
{
    while (errLine < end && *errLine != '\n' && *errLine != '\0')
    {
        printf("%c", *errLine++);
    }
    printf("\n");
}

static const char *get_next_line_pos(const char *lineStart, const char *end)
{
    const char *cur = lineStart;
    while (cur < end)
    {
        if (*cur == '\n')
            break;
        cur++;
    }
    return cur;
}

void print_error_with_pos(const char *textMsg, TErrorFilePos pos)
{
    printf("%s:\n", textMsg);

    int line_pointer_offset = printf("line %d: ", pos.errLineIndex + 1);
    print_error_line(pos.errLineStart, pos.errLineEnd);
    int pointer_offset = line_pointer_offset + (pos.errStart - pos.errLineStart);
    printf("%*c^\n\n", pointer_offset, ' ');
}

void format_error_with_pos(const char *textMsg, TErrorFilePos pos, char *outBuf, size_t bufSize)
{
    if (bufSize == 0)
        return;
    int count = snprintf(outBuf, bufSize, "%s:\nline %d: ", textMsg, pos.errLineIndex + 1);
    if (count < 0 || (size_t)count >= bufSize)
        return;

    size_t remaining = bufSize - (size_t)count - 1;
    size_t lineLen = (size_t)(pos.errLineEnd - pos.errLineStart);
    int prefixLength = snprintf(NULL, 0, "line %d: ", pos.errLineIndex + 1);
    size_t column = pos.errStart > pos.errLineStart ? (size_t)(pos.errStart - pos.errLineStart) : 0;
    size_t caret = (size_t)prefixLength + column;
    if (lineLen + caret + 2 <= remaining)
        snprintf(outBuf + count, remaining + 1, "%.*s\n%*s^",
                 (int)lineLen, pos.errLineStart, (int)caret, "");
    else
        snprintf(outBuf + count, remaining + 1, "%.*s", (int)remaining, pos.errLineStart);
}

TErrorFilePos get_error_file_pos(const char *errStart, const char *errLineStart, int errLineIndex, const char *bufferEnd)
{
    TErrorFilePos pos;
    pos.errStart = errStart;
    pos.errLineStart = errLineStart;
    pos.errLineIndex = errLineIndex;
    pos.errLineEnd = get_next_line_pos(errLineStart, bufferEnd);

    return pos;
}
