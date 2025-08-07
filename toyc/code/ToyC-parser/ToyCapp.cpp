
#include"lexer.h"
#include"parser.h"
#include <fstream>
#include <sstream>
#include <iostream>

int main()
{
    Parser parser;
    auto astRoot = parser.CompUnit();
    astRoot->print();
    return 0;
}

