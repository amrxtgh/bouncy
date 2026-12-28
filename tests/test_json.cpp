#include <stdio.h>

#include "core/utils/json.h"

global_variable u8 Memory[1024 * 1024];

internal json_value *
Parse(const char *Text)
{
    arena Arena = MakeArena(Memory, sizeof(Memory));
    return ParseJson(Text, &Arena);
}

int
main(void)
{
    const char *Text =
        " { \"name\" : \"a\\\"b\\u00e9\\ud83d\\ude00\\n\", \"list\" : [ 1, -2.5e1, [], {} ],\n"
        "   \"yes\" : true, \"no\" : false, \"nothing\" : null } ";
    json_value *Root = Parse(Text);
    Assert(Root && (Root->Type == Json_Object) && (Root->Count == 5));

    // Escapes become UTF-8, also those that come in two halves
    Assert(strcmp(JsonText(JsonMember(Root, "name"), ""), "a\"b\xC3\xA9\xF0\x9F\x98\x80\n") == 0);

    json_value *List = JsonMember(Root, "list");
    Assert(List->Count == 4);
    Assert(JsonNumber(JsonElement(List, 0), 0.0) == 1.0);
    Assert(JsonNumber(JsonElement(List, 1), 0.0) == -25.0);
    Assert(JsonElement(List, 2)->Type == Json_Array);
    Assert(JsonElement(List, 3)->Type == Json_Object);
    Assert(JsonMember(Root, "yes")->Number == 1.0);
    Assert(JsonMember(Root, "no")->Type == Json_Boolean);
    Assert(JsonMember(Root, "nothing")->Type == Json_Null);

    // Missing things give the default, however deep
    Assert(JsonElement(List, 4) == 0);
    Assert(JsonNumber(JsonMember(JsonMember(Root, "a"), "b"), 7.0) == 7.0);
    Assert(strcmp(JsonText(JsonElement(List, 0), "not text"), "not text") == 0);

    // An index must be inside the list it points into
    Assert(JsonIndex(JsonElement(List, 0), 2) == 1);
    Assert(JsonIndex(JsonElement(List, 0), 1) == -1);
    Assert(JsonIndex(JsonElement(List, 1), 100) == -1);
    Assert(JsonIndex(0, 100) == -1);

    // Broken text is refused. Every cut of a good text is broken.
    const char *Broken[] = {"", "{", "[1 2]", "[1,]", "{\"a\" 1}", "{a:1}", "\"x", "tru", "1 2",
                            "[1}", "\"\\u12\"", "\"\\q\"", "-"};
    for(u32 Index = 0; Index < ArrayCount(Broken); ++Index)
    {
        Assert(Parse(Broken[Index]) == 0);
    }
    char Cut[256];
    for(size_t Size = 0; Size + 2 < strlen(Text); ++Size)
    {
        memcpy(Cut, Text, Size);
        Cut[Size] = 0;
        Assert(Parse(Cut) == 0);
    }

    // Nesting without end and a full arena are errors, not crashes
    char Deep[1024];
    memset(Deep, '[', sizeof(Deep) - 1);
    Deep[sizeof(Deep) - 1] = 0;
    Assert(Parse(Deep) == 0);
    arena Small = MakeArena(Memory, 128);
    Assert(ParseJson(Text, &Small) == 0);

    printf("all json tests passed\n");
    return 0;
}
