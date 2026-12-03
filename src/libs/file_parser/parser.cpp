#include "parser.hpp"
#include "parser_exceptions.hpp"
#include "types.hpp"

#include <memory>
#include <string>
#include <vector>

namespace file_parser
{
    AstParser::AstParser(std::string filePath)
        : filePath(std::move(filePath))
    {
        file.reset(std::fopen(this->filePath.c_str(), "rb"));
        if (file)
            tokenizer.reset(tokenizer_from_file_data(file.get()));
    }

    FileUPtr AstParser::ParseFileTree()
    {
        if (!file)
            throw InvalidFileExc(this->filePath, "Can't open file to parse");
        if (!tokenizer || isErr())
            throw InvalidFileExc(this->filePath, "Invalid file to parse");

        return this->parseFileRule();
    }

    void AstParser::nextToken()
    {
        this->curTok = token_soft_read(tokenizer.get());
        if (is_tokenizer_error(tokenizer.get()))
        {
            TTokenizerError error = get_tokenizer_error(tokenizer.get());
            throw TokenizerExc(error);
        }
    }

    TToken AstParser::peekNextToken()
    {
        auto pos = this->savePos();
        this->nextToken();
        TToken token = this->curTok;

        this->rewind(pos);
        return token;
    }

    bool AstParser::acceptTok(TokenTypes type)
    {
        int pos = this->savePos();
        this->nextToken();
        if (!this->checkTokType(type))
        {
            this->rewind(pos);
            return false;
        }
        return true;
    }

    void AstParser::readPassTokens()
    {
        while (acceptTok(NEWLINE))
        {
            continue;
        }
    }

    void AstParser::markError(const std::string &ruleName, TToken errToken)
    {
        if (errToken.lineno < 0)
            return;
        if (this->isErrMark)
        {
            if (this->errMark.lineno > errToken.lineno)
                return;
            if (this->errMark.lineno == errToken.lineno &&
                this->errMark.col > errToken.col)
                return;
        }
        this->isErrMark = true;
        this->errMark = SyntaxError(errToken, ruleName, errToken.lineno, errToken.col);
    }
} // namespace file_parser
