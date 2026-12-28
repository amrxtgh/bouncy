#pragma once
#include <stdlib.h>
#include "core/utils/types.h"
#include "core/utils/arena.h"

// A small JSON reader. The whole text becomes a tree of json_values in an arena.
//
// Every lookup accepts a null value and returns null or the default, so a chain such as
// JsonMember(JsonMember(Root, "a"), "b") needs no checks in between.

#define MAX_JSON_DEPTH 64

enum json_type
{
    Json_Null,
    Json_Boolean,
    Json_Number,
    Json_String,
    Json_Array,
    Json_Object,
};

struct json_value
{
    json_type Type;
    f64 Number;       // numbers, and 0 or 1 for booleans
    const char *Text; // strings, zero-terminated UTF-8
    const char *Key;  // set when the value is a member of an object
    json_value *First;
    json_value *Next;
    u32 Count;
};

struct json_parser
{
    const char *At; // the text ends with a zero byte
    arena *Arena;
    b32 Failed;
};

inline void
SkipSpace(json_parser *Parser)
{
    while((*Parser->At == ' ') || (*Parser->At == '\t') || (*Parser->At == '\n') || (*Parser->At == '\r'))
    {
        ++Parser->At;
    }
}

// Skips the expected character, or fails.
inline void
Expect(json_parser *Parser, char Character)
{
    SkipSpace(Parser);
    if(*Parser->At == Character)
    {
        ++Parser->At;
    }
    else
    {
        Parser->Failed = true;
    }
}

// Four hex digits, after "\u".
inline u32
ParseHex4(json_parser *Parser)
{
    u32 Result = 0;
    for(u32 Index = 0; (Index < 4) && !Parser->Failed; ++Index)
    {
        char C = *Parser->At;
        u32 Digit = 0;
        if((C >= '0') && (C <= '9')) {Digit = C - '0';}
        else if((C >= 'a') && (C <= 'f')) {Digit = C - 'a' + 10;}
        else if((C >= 'A') && (C <= 'F')) {Digit = C - 'A' + 10;}
        else {Parser->Failed = true;}

        if(!Parser->Failed)
        {
            Result = 16 * Result + Digit;
            ++Parser->At;
        }
    }
    return Result;
}

inline char *
PutUtf8(char *Out, u32 Code)
{
    if(Code < 0x80)
    {
        *Out++ = (char)Code;
    }
    else if(Code < 0x800)
    {
        *Out++ = (char)(0xC0 | (Code >> 6));
        *Out++ = (char)(0x80 | (Code & 0x3F));
    }
    else if(Code < 0x10000)
    {
        *Out++ = (char)(0xE0 | (Code >> 12));
        *Out++ = (char)(0x80 | ((Code >> 6) & 0x3F));
        *Out++ = (char)(0x80 | (Code & 0x3F));
    }
    else
    {
        *Out++ = (char)(0xF0 | (Code >> 18));
        *Out++ = (char)(0x80 | ((Code >> 12) & 0x3F));
        *Out++ = (char)(0x80 | ((Code >> 6) & 0x3F));
        *Out++ = (char)(0x80 | (Code & 0x3F));
    }
    return Out;
}

inline const char *
ParseString(json_parser *Parser)
{
    const char *Result = "";
    Expect(Parser, '"');

    // An escape is never shorter than the bytes it stands for, so this is enough room.
    const char *End = Parser->At;
    while(*End && (*End != '"'))
    {
        End += ((End[0] == '\\') && End[1]) ? 2 : 1;
    }
    size_t Size = (size_t)(End - Parser->At) + 1;

    if(!*End || !ArenaHasRoom(Parser->Arena, Size))
    {
        Parser->Failed = true;
    }
    if(!Parser->Failed)
    {
        char *Out = PushArray(Parser->Arena, Size, char);
        Result = Out;
        while((Parser->At < End) && !Parser->Failed)
        {
            char C = *Parser->At++;
            if(C != '\\')
            {
                *Out++ = C;
                continue;
            }

            C = *Parser->At++;
            switch(C)
            {
                case '"': case '\\': case '/': {*Out++ = C;} break;
                case 'b': {*Out++ = '\b';} break;
                case 'f': {*Out++ = '\f';} break;
                case 'n': {*Out++ = '\n';} break;
                case 'r': {*Out++ = '\r';} break;
                case 't': {*Out++ = '\t';} break;
                case 'u':
                {
                    u32 Code = ParseHex4(Parser);
                    // Characters past 0xFFFF come as two halves.
                    if((Code >= 0xD800) && (Code < 0xDC00) && (Parser->At[0] == '\\') && (Parser->At[1] == 'u'))
                    {
                        Parser->At += 2;
                        u32 Low = ParseHex4(Parser);
                        Code = 0x10000 + ((Code - 0xD800) << 10) + ((Low - 0xDC00) & 0x3FF);
                    }
                    Out = PutUtf8(Out, Code);
                } break;
                default: {Parser->Failed = true;} break;
            }
        }
        *Out = 0;
        Expect(Parser, '"');
    }

    return Result;
}

inline b32
SkipWord(json_parser *Parser, const char *Word)
{
    size_t Size = strlen(Word);
    b32 Result = (strncmp(Parser->At, Word, Size) == 0);
    if(Result)
    {
        Parser->At += Size;
    }
    return Result;
}

inline json_value *
ParseValue(json_parser *Parser, u32 Depth)
{
    if((Depth > MAX_JSON_DEPTH) || !ArenaHasRoom(Parser->Arena, sizeof(json_value)))
    {
        Parser->Failed = true;
    }
    if(Parser->Failed)
    {
        return 0;
    }

    json_value *Result = PushArray(Parser->Arena, 1, json_value);
    SkipSpace(Parser);
    char C = *Parser->At;

    if((C == '{') || (C == '['))
    {
        b32 IsObject = (C == '{');
        char Close = IsObject ? '}' : ']';
        Result->Type = IsObject ? Json_Object : Json_Array;
        ++Parser->At;
        SkipSpace(Parser);

        json_value **Last = &Result->First;
        while((*Parser->At != Close) && !Parser->Failed)
        {
            if(Result->Count > 0)
            {
                Expect(Parser, ',');
            }

            const char *Key = 0;
            if(IsObject)
            {
                Key = ParseString(Parser);
                Expect(Parser, ':');
            }

            json_value *Child = ParseValue(Parser, Depth + 1);
            if(Child)
            {
                Child->Key = Key;
                *Last = Child;
                Last = &Child->Next;
                ++Result->Count;
            }
            SkipSpace(Parser);
        }
        if(!Parser->Failed)
        {
            ++Parser->At;
        }
    }
    else if(C == '"')
    {
        Result->Type = Json_String;
        Result->Text = ParseString(Parser);
    }
    else if((C == '-') || ((C >= '0') && (C <= '9')))
    {
        char *End = 0;
        Result->Type = Json_Number;
        Result->Number = strtod(Parser->At, &End);
        Parser->Failed = (End == Parser->At);
        Parser->At = End;
    }
    else if(SkipWord(Parser, "true"))
    {
        Result->Type = Json_Boolean;
        Result->Number = 1.0;
    }
    else if(SkipWord(Parser, "false"))
    {
        Result->Type = Json_Boolean;
    }
    else if(!SkipWord(Parser, "null"))
    {
        Parser->Failed = true;
    }

    return Result;
}

// Text must end with a zero byte. Returns null if it is not valid JSON.
inline json_value *
ParseJson(const char *Text, arena *Arena)
{
    json_parser Parser = {Text, Arena, false};
    json_value *Result = ParseValue(&Parser, 0);
    if(!Parser.Failed)
    {
        SkipSpace(&Parser);
        Parser.Failed = (*Parser.At != 0);
    }
    return Parser.Failed ? 0 : Result;
}

//
// Lookups
//

inline json_value *
JsonMember(json_value *Object, const char *Key)
{
    json_value *Result = 0;
    if(Object && (Object->Type == Json_Object))
    {
        for(json_value *Child = Object->First; Child && !Result; Child = Child->Next)
        {
            if(strcmp(Child->Key, Key) == 0)
            {
                Result = Child;
            }
        }
    }
    return Result;
}

// The children of an array, one after another through Next.
inline json_value *
JsonFirst(json_value *Array)
{
    return (Array && (Array->Type == Json_Array)) ? Array->First : 0;
}

inline json_value *
JsonElement(json_value *Array, u32 Index)
{
    json_value *Result = JsonFirst(Array);
    while(Result && Index--)
    {
        Result = Result->Next;
    }
    return Result;
}

inline f64
JsonNumber(json_value *Value, f64 Default)
{
    b32 Usable = Value && (Value->Type == Json_Number) && isfinite(Value->Number);
    return Usable ? Value->Number : Default;
}

// An index into a list of Count entries, or -1 if the value is missing or out of range.
inline s32
JsonIndex(json_value *Value, u32 Count)
{
    f64 Number = JsonNumber(Value, -1.0);
    return ((Number >= 0.0) && (Number < (f64)Count)) ? (s32)Number : -1;
}

inline const char *
JsonText(json_value *Value, const char *Default)
{
    return (Value && (Value->Type == Json_String)) ? Value->Text : Default;
}
