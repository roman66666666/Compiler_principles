#include "parser.h"
#include <fstream>
#include <sstream>

std::string readScFileToString(const std::string& filePath) {
    std::ifstream fin(filePath, std::ios::in | std::ios::binary);
    if (!fin) {
        throw std::runtime_error("无法打开SC源文件: " + filePath);
    }

    std::ostringstream buffer;
    buffer << fin.rdbuf(); // 将文件内容一次性读入字符串流
    return buffer.str();
}

Parser::Parser() {
    pos = 0;
    // 获取源代码，转为string
    std::string sourceCode = readScFileToString("D:\\test1.sc");

    // 创建词法分析器
    Lexer lexer(sourceCode);

    // 执行词法分析
    tokens = lexer.tokenize();
}
void Parser::error(const string& msg) {
    cerr << "Syntax error: " << msg << " at token: " << tokens[pos].lexeme << endl;
    exit(1);
}
void Parser::match(TokenType expected) {
    if (tokens[pos].type == expected) {
        pos++;
    }
    else {
        error("Expected " + to_string(static_cast<int>(expected)) + ", got " + to_string(static_cast<int>(tokens[pos].type)));
    }
}

unique_ptr<ASTNode> Parser::PrimaryExpr() {
    auto node = make_unique<ExprNode>("Primary");
    if (tokens[pos].type == TokenType::IDENTIFIER) {
        node->children.emplace_back(make_unique<ExprNode>(tokens[pos].lexeme));
        match(TokenType::IDENTIFIER);
        if (tokens[pos].type == TokenType::LPAREN) {
            match(TokenType::LPAREN);
            if (tokens[pos].type != TokenType::RPAREN) {
                node->children.push_back(Expr());
                while (tokens[pos].type == TokenType::COMMA) {
                    match(TokenType::COMMA);
                    node->children.push_back(Expr());
                }
            }
            match(TokenType::RPAREN);
        }
    }
    else if (tokens[pos].type == TokenType::NUMBER) {
        bool isFloat = tokens[pos].lexeme.find('.') != std::string::npos;
        node->children.emplace_back(make_unique<NumberNode>(tokens[pos].lexeme, isFloat));
        match(TokenType::NUMBER);
    }
    else if (tokens[pos].type == TokenType::LPAREN) {
        match(TokenType::LPAREN);
        node->children.push_back(Expr());
        match(TokenType::RPAREN);
    }
    else {
        error("Unexpected token in PrimaryExpr");
    }
    return node;
}

unique_ptr<ASTNode>Parser::UnaryExpr() {
    if (tokens[pos].type == TokenType::ADD || tokens[pos].type == TokenType::SUB || tokens[pos].type == TokenType::NOT) {
        auto node = make_unique<ExprNode>(tokens[pos].lexeme);
        match(tokens[pos].type);
        node->children.push_back(UnaryExpr());
        return node;
    }
    else {
        return PrimaryExpr();
    }
}

unique_ptr<ASTNode>Parser::MulExpr() {
    auto node = UnaryExpr();
    while (tokens[pos].type == TokenType::MUL || tokens[pos].type == TokenType::DIV || tokens[pos].type == TokenType::MOD) {
        auto opNode = make_unique<ExprNode>(tokens[pos].lexeme);
        match(tokens[pos].type);
        opNode->children.push_back(move(node));
        opNode->children.push_back(UnaryExpr());
        node = move(opNode);
    }
    return node;
}

unique_ptr<ASTNode> Parser::AddExpr() {
    auto node = MulExpr();
    while (tokens[pos].type == TokenType::ADD || tokens[pos].type == TokenType::SUB) {
        auto opNode = make_unique<ExprNode>(tokens[pos].lexeme);
        match(tokens[pos].type);
        opNode->children.push_back(move(node));
        opNode->children.push_back(MulExpr());
        node = move(opNode);
    }
    return node;
}

unique_ptr<ASTNode>Parser::RelExpr() {
    auto node = AddExpr();
    while (tokens[pos].type == TokenType::LT || tokens[pos].type == TokenType::GT || tokens[pos].type == TokenType::LE || tokens[pos].type == TokenType::GE || tokens[pos].type == TokenType::EQ || tokens[pos].type == TokenType::NE) {
        auto opNode = make_unique<ExprNode>(tokens[pos].lexeme);
        match(tokens[pos].type);
        opNode->children.push_back(move(node));
        opNode->children.push_back(AddExpr());
        node = move(opNode);
    }
    return node;
}

unique_ptr<ASTNode>Parser::LAndExpr() {
    auto node = RelExpr();
    while (tokens[pos].type == TokenType::AND) {
        auto opNode = make_unique<ExprNode>(tokens[pos].lexeme);
        match(tokens[pos].type);
        opNode->children.push_back(move(node));
        opNode->children.push_back(RelExpr());
        node = move(opNode);
    }
    return node;
}

unique_ptr<ASTNode>Parser::LOrExpr() {
    auto node = LAndExpr();
    while (tokens[pos].type == TokenType::OR) {
        auto opNode = make_unique<ExprNode>(tokens[pos].lexeme);
        match(tokens[pos].type);
        opNode->children.push_back(move(node));
        opNode->children.push_back(LAndExpr());
        node = move(opNode);
    }
    return node;
}

unique_ptr<ASTNode>Parser::Expr() {
    return LOrExpr();
}

unique_ptr<ASTNode>Parser::Param() {
    auto node = make_unique<ExprNode>("Param");
    match(TokenType::INT);
    node->children.emplace_back(make_unique<ExprNode>(tokens[pos].lexeme));
    match(TokenType::IDENTIFIER);
    return node;
}

unique_ptr<ASTNode>Parser::FuncDef() {
    string retType = (tokens[pos].type == TokenType::INT) ? "int" : "void";
    match(tokens[pos].type);
    string funcName = tokens[pos].lexeme;
    match(TokenType::IDENTIFIER);
    auto funcNode = make_unique<FuncDefNode>(retType, funcName);
    match(TokenType::LPAREN);
    if (tokens[pos].type == TokenType::INT) {
        funcNode->params.push_back(Param());
        while (tokens[pos].type == TokenType::COMMA) {
            match(TokenType::COMMA);
            funcNode->params.push_back(Param());
        }
    }
    match(TokenType::RPAREN);
    funcNode->body = Block();
    return funcNode;
}

unique_ptr<ASTNode>Parser::Block() {
    auto blockNode = make_unique<StmtNode>("Block");
    match(TokenType::LBRACE);
    while (tokens[pos].type != TokenType::RBRACE) {
        blockNode->children.push_back(Stmt());
    }
    match(TokenType::RBRACE);
    return blockNode;
}

unique_ptr<ASTNode>Parser::Stmt3() {
    unique_ptr<StmtNode>stmtNode;
    stmtNode = make_unique<StmtNode>("ExprStmt");
    stmtNode->children.push_back(Expr());
    match(TokenType::SEMICOLON);
    return stmtNode;
}
unique_ptr<ASTNode>Parser::Stmt4() {
    unique_ptr<StmtNode>stmtNode;
    stmtNode = make_unique<StmtNode>("AssignStmt");
    stmtNode->children.emplace_back(make_unique<ExprNode>(tokens[pos].lexeme));
    match(TokenType::IDENTIFIER);
    match(TokenType::ASSIGN);
    stmtNode->children.push_back(Expr());
    match(TokenType::SEMICOLON);
    return stmtNode;
}
unique_ptr<ASTNode>Parser::Stmt5() {
    unique_ptr<StmtNode>stmtNode;
    stmtNode = make_unique<StmtNode>("DeclareStmt");

    match(TokenType::INT);
    stmtNode->children.emplace_back(make_unique<ExprNode>(tokens[pos].lexeme));
    
    match(TokenType::IDENTIFIER);
    if (tokens[pos].type == TokenType::ASSIGN) {
        match(TokenType::ASSIGN);
        stmtNode->children.push_back(Expr());
    }
    match(TokenType::SEMICOLON);
    return stmtNode;
}
unique_ptr<ASTNode>Parser::Stmt6() {
    unique_ptr<StmtNode>stmtNode;
    stmtNode = make_unique<StmtNode>("IfStmt");
    match(TokenType::IF);
    match(TokenType::LPAREN);
    stmtNode->children.push_back(Expr());
    match(TokenType::RPAREN);
    stmtNode->children.push_back(Stmt());
    if (tokens[pos].type == TokenType::ELSE) {

        match(TokenType::ELSE);
        stmtNode->children.push_back(Stmt());
    }
    return stmtNode;
}
unique_ptr<ASTNode>Parser::Stmt7() {
    unique_ptr<StmtNode>stmtNode;
    stmtNode = make_unique<StmtNode>("WhileStmt");
    match(TokenType::WHILE);
    match(TokenType::LPAREN);
    stmtNode->children.push_back(Expr());
    match(TokenType::RPAREN);
    stmtNode->children.push_back(Stmt());
    return stmtNode;
}
unique_ptr<ASTNode>Parser::Stmt10() {
    unique_ptr<StmtNode>stmtNode;
    stmtNode = make_unique<StmtNode>("ReturnStmt");
    match(TokenType::RETURN);
    if (tokens[pos].type != TokenType::SEMICOLON) {
        stmtNode->children.push_back(Expr());
    }
    match(TokenType::SEMICOLON);
    return stmtNode;
}
unique_ptr<ASTNode>Parser::Stmt() {
    unique_ptr<ASTNode>stmtNode;
    if (tokens[pos].type == TokenType::LBRACE) {
        stmtNode = Block();
    }
    else if (tokens[pos].type == TokenType::SEMICOLON) {
        stmtNode = make_unique<StmtNode>("EmptyStmt");
        match(TokenType::SEMICOLON);
    }
    else if ((tokens[pos].type == TokenType::IDENTIFIER && tokens[pos + 1].type != TokenType::ASSIGN) ||
        tokens[pos].type == TokenType::NUMBER || tokens[pos].type == TokenType::LPAREN ||
        (tokens[pos].type == TokenType::IDENTIFIER && tokens[pos + 1].type == TokenType::LPAREN) ||
        tokens[pos].type == TokenType::ADD || tokens[pos].type == TokenType::SUB || tokens[pos].type == TokenType::NOT)
    {
        stmtNode = Stmt3();
    }
    else if (tokens[pos].type == TokenType::IDENTIFIER && tokens[pos + 1].type == TokenType::ASSIGN) {
        stmtNode = Stmt4();
    }
    else if (tokens[pos].type == TokenType::INT) {
        stmtNode = Stmt5();
    }
    else if (tokens[pos].type == TokenType::IF) {
        stmtNode = Stmt6();
    }
    else if (tokens[pos].type == TokenType::WHILE) {
        stmtNode = Stmt7();
    }
    else if (tokens[pos].type == TokenType::BREAK) {
        stmtNode = make_unique<StmtNode>("BraekStmt");
        match(TokenType::BREAK);
        match(TokenType::SEMICOLON);
    }
    else if (tokens[pos].type == TokenType::CONTINUE) {
        stmtNode = make_unique<StmtNode>("ContinueStmt");
        match(TokenType::CONTINUE);
        match(TokenType::SEMICOLON);
    }
    else if (tokens[pos].type == TokenType::RETURN) {
        stmtNode = Stmt10();
    }
    else {
        error("Unexpected token in Stmt");
    }
    return stmtNode;
}

unique_ptr<ASTNode>Parser::CompUnit() {
    auto compNode = make_unique<CompUnitNode>();
    compNode->funcs.push_back(FuncDef());
    while (pos < tokens.size() && tokens[pos].type != TokenType::END_OF_FILE) {
        compNode->funcs.push_back(FuncDef());
    }
    return compNode;
}