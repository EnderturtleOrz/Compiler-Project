#include<bits/stdc++.h>
#include <fstream>
#include <vector>
using namespace std;

bool useUpperCase = false;
bool useAST = false;
map <string, string> upperToken2LowerToken;
map <string, string> lowerToken2UpperToken;

void initTokenMaps() {
    vector<pair<string, string>> tokens = {
        {"NUL", "null"}, {"TRUE", "true"}, {"FALSE", "false"}, {"TVOID", "void"},
        {"TINT", "int"}, {"TSTRING", "string"}, {"TBOOL", "bool"}, {"IF", "if"},
        {"ELSE", "else"}, {"WHILE", "while"}, {"FOR", "for"}, {"RETURN", "return"},
        {"NEW", "new"}, {"VAR", "var"}, {"GLOBAL", "global"}, {"SEMICOLON", ";"},
        {"COMMA", ","}, {"LBRACE", "{"}, {"RBRACE", "}"}, {"LPAREN", "("},
        {"RPAREN", ")"}, {"LBRACKET", "["}, {"RBRACKET", "]"}, {"STAR", "*"},
        {"PLUS", "+"}, {"MINUS", "-"}, {"LSHIFT", "<<"}, {"RLSHIFT", ">>"},
        {"RASHIFT", ">>>"}, {"LESS", "<"}, {"LESSEQ", "<="}, {"GREAT", ">"},
        {"GREATEQ", ">="}, {"EQ", "=="}, {"NEQ", "!="}, {"LAND", "&"},
        {"LOR", "|"}, {"BAND", "[&]"}, {"BOR", "[|]"}, {"NOT", "!"},
        {"TILDE", "~"}, {"ASSIGN", "="}, {"ID", "id"}, {"INTLITERAL", "intliteral"},
        {"STRINGLITERAL", "stringliteral"}, {"COMMENT", "comment"}
    };
    for (const auto& token : tokens) {
        upperToken2LowerToken[token.first] = token.second;
        lowerToken2UpperToken[token.second] = token.first;
    }
}

const string EPSILON = "''";
const string synthetic_start = "S";
const string sentinel = "$";

struct Rule {
    string lhs;
    vector<string> rhs;
};

struct Grammar {
    vector<Rule> rules;
    set<string> terminals;
    set<string> nonterminals;
    string start;
};


Grammar grammar;
set<string> nullable;
map<string, set<string>> first;
map<string, set<string>> follow;
map<string, map<string, vector<Rule>>> transition;


set<string> setUnion(const set<string>& set1, const set<string>& set2) {
    set<string> u(set1.begin(), set1.end());
    u.insert(set2.begin(), set2.end());
    return u;
}

void addToSetMap(map<string, set<string>> &m, const string &key, const string &elt, bool &changed) {
    if (m[key].find(elt) == m[key].end()) {
        m[key].insert(elt);
        changed = true;
    }
}


set<string> computeNullable(const Grammar &grammar) {
    set<string> localNullable;
    bool fixpoint = false;
    while (!fixpoint) {
        fixpoint = true;
        for (auto &rule : grammar.rules) {
            bool allNullable = true;
            for (auto &sym : rule.rhs) {
                if (localNullable.find(sym) == localNullable.end()) {
                    allNullable = false;
                    break;
                }
            }
            if (allNullable && localNullable.find(rule.lhs) == localNullable.end()) {
                localNullable.insert(rule.lhs);
                fixpoint = false;
            }
        }
    }
    return localNullable;
}


set<string> firstRhs(const vector<string> &rhs, const set<string> &nullable, map<string, set<string>> &first) {
    set<string> result;
    for (size_t i = 0; i < rhs.size(); i++) {
        result = setUnion(result, first[rhs[i]]);
        if (nullable.find(rhs[i]) == nullable.end()) break;
    }
    return result;
}

map<string, set<string>> computeFirst(const Grammar &grammar, const set<string> &nullable) {
    map<string, set<string>> localFirst;
    for (auto &terminal : grammar.terminals) {
        localFirst[terminal] = { terminal };
    }
    for (auto &nonterminal : grammar.nonterminals) {
        localFirst[nonterminal] = set<string>();
    }
    bool changed = true;
    while (changed) {
        changed = false;
        for (auto &rule : grammar.rules) {
            set<string> frhs = firstRhs(rule.rhs, nullable, localFirst);
            for (auto &terminal : frhs) {
                addToSetMap(localFirst, rule.lhs, terminal, changed);
            }
        }
    }
    return localFirst;
}


map<string, set<string>> computeFollow(const Grammar &grammar, const set<string> &nullable, const map<string, set<string>> &first) {
    map<string, set<string>> localFollow;
    for (auto &nonterminal : grammar.nonterminals) {
        localFollow[nonterminal] = set<string>();
    }
    localFollow[grammar.start].insert(sentinel);
    bool changed = true;
    while (changed) {
        changed = false;
        for (auto &rule : grammar.rules) {
            set<string> rule_follow = localFollow[rule.lhs];
            for (int i = rule.rhs.size() - 1; i >= 0; i--) {
                if (grammar.nonterminals.find(rule.rhs[i]) != grammar.nonterminals.end()) {
                    for (auto &terminal : rule_follow) {
                        addToSetMap(localFollow, rule.rhs[i], terminal, changed);
                    }
                }
                if (nullable.find(rule.rhs[i]) != nullable.end()) {
                    rule_follow = setUnion(rule_follow, first.at(rule.rhs[i]));
                } else {
                    rule_follow = first.at(rule.rhs[i]);
                }
            }
        }
    }
    return localFollow;
}


void computeLL1Tables(Grammar &grammar) {
    nullable = computeNullable(grammar);
    first = computeFirst(grammar, nullable);
    follow = computeFollow(grammar, nullable, first);

    transition.clear();
    for (auto &n : grammar.nonterminals) {
        transition[n] = map<string, vector<Rule>>();
        for (auto &t : grammar.terminals) {
            transition[n][t] = vector<Rule>();
        }
    }
    for (auto &rule : grammar.rules) {
        set<string> firstSet = firstRhs(rule.rhs, nullable, first);
        for (auto &a : firstSet) {
            transition[rule.lhs][a].push_back(rule);
        }
        bool allNullable = true;
        for (auto &x : rule.rhs) {
            if (nullable.find(x) == nullable.end()) {
                allNullable = false;
                break;
            }
        }
        if (allNullable) {
            for (auto &a : follow[rule.lhs]) {
                transition[rule.lhs][a].push_back(rule);
            }
        }
    }
}


void displayTables(string &firstFollowFileName, string &llTableFileName) {
    ofstream firstFollowOut(firstFollowFileName);
    firstFollowOut << "Nonterminal\tNullable?\tFirst\tFollow\n";
    for (auto &nonterminal : grammar.nonterminals) {
        string nullableStr = (nullable.find(nonterminal) != nullable.end() ? "Yes" : "No");
        ostringstream firstStream, followStream;
        for (auto &t : first[nonterminal]) firstStream << t << " ";
        for (auto &t : follow[nonterminal]) followStream << t << " ";
        firstFollowOut << nonterminal << "\t" << nullableStr << "\t" << firstStream.str() << "\t" << followStream.str() << "\n";
    }
    firstFollowOut.close();
    
    ofstream llTableOut(llTableFileName);
    llTableOut << "\t";
    for (auto &terminal : grammar.terminals) {
        llTableOut << terminal << "\t";
    }
    llTableOut << "\n";
    for (auto &nonterminal : grammar.nonterminals) {
        llTableOut << nonterminal << "\t";
    
        for (auto &terminal : grammar.terminals) {
            vector<Rule> ruleList = transition[nonterminal][terminal];
            ostringstream cellContent;
            for (size_t i = 0; i < ruleList.size(); i++) {
                if (i > 0) cellContent << " | ";
                cellContent << ruleList[i].lhs << " ::= ";
                for (auto &sym : ruleList[i].rhs) cellContent << sym << " ";
            }
            llTableOut << cellContent.str() << "\t";
        }
        llTableOut << "\n";
    }
    llTableOut.close();
}

bool parseGrammar(string &grammarFileName, vector<Rule> &rules, set<string> &nonterminals, set<string> &terminals, string &start) {
    ifstream grammarFile(grammarFileName);
    if (!grammarFile) {
        cerr << "Error opening grammar file." << endl;
        return false;
    }
    stringstream buffer;
    buffer << grammarFile.rdbuf();
    grammarFile.close();

    nonterminals.insert(synthetic_start);
    istringstream iss(buffer.str());
    string line;
    while (getline(iss, line)) {
        size_t pos = line.find("::=");
        if (pos == string::npos) continue;

        istringstream ruleStream(line);
        string lhs, arrow, symbol;
        vector<string> rhs;

        ruleStream >> lhs >> arrow;
        while (ruleStream >> symbol) {
            if (symbol == "''") continue;
            rhs.push_back(symbol);
        }
        rules.push_back({lhs, rhs});
        nonterminals.insert(lhs);
    }

    terminals.insert(sentinel);
    for (auto &rule : rules) {
        for (auto &symbol : rule.rhs) {
            if (nonterminals.find(symbol) == nonterminals.end()) {
                terminals.insert(symbol);
            }
        }
    }

    start = rules[0].lhs;
    rules.push_back({synthetic_start, {start, sentinel}});
    return true;
}

struct Node {
    string tokenclass;
    string value;
    bool terminal = false;
    vector<Node*> children;
    Node* parent = nullptr;
};

std::string escapeString(const std::string& input) {
    std::string escaped;
    for (char c : input) {
        switch (c) {
            case '\"': escaped += "\\\""; break; 
            case '\\': escaped += "\\\\"; break; 
            case '\n': escaped += "\\n"; break;  
            case '\t': escaped += "\\t"; break;  
            case '\r': escaped += "\\r"; break;  
            default: escaped += c; break;        
        }
    }
    return escaped;
}

void compressAST_2(Node* node) {
    if (!node) return;

    for (auto* child : node->children) {
        child->parent = node;
        compressAST_2(child);
    }
    if(node->tokenclass == "exps" || node->tokenclass == "exps'" || node->tokenclass == "gexps" || node->tokenclass == "gexps'" || node->tokenclass == "gexp") {
        // delet exps and replace with its children
        node->parent->children.erase(
            remove_if(node->parent->children.begin(), node->parent->children.end(),
                      [node](Node* child) { return child == node; }),
            node->parent->children.end());
        for (auto* child : node->children) {
            child->parent = node->parent;
            node->parent->children.push_back(child);
        }
        node->children.clear();
        node->tokenclass = "";
        node->value = "";
        delete node;
    }
    else if (node->tokenclass == "primary") {
        // replace it value with its first children
        if (!node->children.empty()) {
            node->value = node->children[0]->value;
            node->tokenclass = node->children[0]->tokenclass;
            node->terminal = node->children[0]->terminal;
            // delete the first child
            Node* firstChild = node->children[0];
            node->children.erase(node->children.begin());
            delete firstChild;
        }
    }
    else if (node->tokenclass == "fdecl") {
        // replace it value with its second children and add "func:" in front of it
        if (node->children.size() > 1) {
            node->value = "funcDef: " + node->children[1]->value;
            node->tokenclass = node->children[1]->tokenclass;
            node->terminal = node->children[1]->terminal;
            // delete the first child
            Node* firstChild = node->children[1];
            node->children.erase(node->children.begin()+1);
            delete firstChild;
        }
    }
    else if (node->tokenclass == "stmt") {
        // replace it value with its first children
        if (!node->children.empty()) {
            node->value = node->children[0]->value;
            node->tokenclass = node->children[0]->tokenclass;
            node->terminal = node->children[0]->terminal;
            // delete the first child
            Node* firstChild = node->children[0];
            node->children.erase(node->children.begin());
            delete firstChild;
        }
    }
    else if (node->tokenclass == "else_stmt") {
        // replace it value with its first children
        if (!node->children.empty()) {
            node->value = node->children[0]->value;
            node->tokenclass = node->children[0]->tokenclass;
            node->terminal = node->children[0]->terminal;
            // delete the first child
            Node* firstChild = node->children[0];
            node->children.erase(node->children.begin());
            delete firstChild;
        }
    }
    else if (node->tokenclass == "vdecl") {
        // replace it value with its third child
        // add "var:" in front of the first child
        if (node->children.size() > 2) {
            node->value = node->children[2]->value;
            node->tokenclass = node->children[2]->tokenclass;
            node->terminal = node->children[2]->terminal;
            // delete the third child
            Node* thirdChild = node->children[2];
            node->children.erase(node->children.begin()+2);
            node->children[1]->value = "varDef: " + node->children[1]->value;
            delete thirdChild;

            Node* firstChild = node->children[0];
            node->children.erase(node->children.begin());
            delete firstChild;
        }
    }
    else if (node->tokenclass == "gdecl") {
        // replace it value with its third child
        // add "var:" in front of the first child
        if (node->children.size() > 2) {
            node->value = node->children[2]->value;
            node->tokenclass = node->children[2]->tokenclass;
            node->terminal = node->children[2]->terminal;
            // delete the third child
            Node* thirdChild = node->children[2];
            node->children.erase(node->children.begin()+2);
            node->children[1]->value = "globalDef: " + node->children[1]->value;
            delete thirdChild;

            Node* firstChild = node->children[0];
            node->children.erase(node->children.begin());
            delete firstChild;
        }
    }
    else if (node->tokenclass == "exp" && node->children.size() > 1 && node->children[1]->tokenclass == "exp'") {
        if(node->children[1]->children.size() > 0) {
            // replace node exp with node->children[1]->children[0]
            // replace node exp' with node->children[1]->children[1]
            node->value = node->children[1]->children[0]->value;
            node->tokenclass = node->children[1]->children[0]->tokenclass;
            node->terminal = node->children[1]->children[0]->terminal;
            // delete the first child
            node->children[1]->value = node->children[1]->children[1]->value;
            node->children[1]->tokenclass = node->children[1]->children[1]->tokenclass;
            node->children[1]->terminal = node->children[1]->children[1]->terminal;
            Node* firstChild = node->children[1]->children[0];
            node->children[1]->children.erase(node->children[1]->children.begin());
            delete firstChild;
            Node * secondChild = node->children[1]->children[0];
            node->children[1]->children.erase(node->children[1]->children.begin());
            delete secondChild;
        }
    }
    else if (node->tokenclass == "if_stmt") {
        // replace it value with its first children
        if (!node->children.empty()) {
            node->value = node->children[0]->value;
            node->tokenclass = node->children[0]->tokenclass;
            node->terminal = node->children[0]->terminal;
            // delete the first child
            Node* firstChild = node->children[0];
            node->children.erase(node->children.begin());
            delete firstChild;
        }
    }
    else if (node->tokenclass == "t") {
        string newValue = node->children[0]->value + 
                          node->children[1]->children[0]->value + 
                          node->children[1]->children[1]->value;
        node->value = newValue;
        for (auto * child : node->children) {
            delete child;
        }
        node->children.clear();
    }
    if (node->tokenclass == "arr_idx") {
        string newValue = "";
        for (auto * child : node->children) {
            newValue += child->value;
        }
        node->value = newValue;
        for (auto * child : node->children) {
            delete child;
        }
        node->children.clear();
    }
    if (node->children.size() > 0 && node->children[0]->tokenclass == "assign") {
        node->children[0]->value = node->children[0]->children[0]->value;
        node->children[0]->tokenclass = node->children[0]->children[0]->tokenclass;
        node->children[0]->terminal = node->children[0]->children[0]->terminal;

        node->children[0]->children[0]->value = node->value;
        node->children[0]->children[0]->tokenclass = node->tokenclass;
        node->children[0]->children[0]->terminal = node->terminal;

        node->value = "";
        node->tokenclass = "";
        node->terminal = false;
    }

    vector<Node*> needToDelete;

    for (auto * child : node->children) {
        if(child->value == "") {
            for(auto * grandChild : child->children) {
                grandChild->parent = node;
                node->children.push_back(grandChild);
            }
            child->children.clear();
            needToDelete.push_back(child);
        }
    }
    for(auto * child : needToDelete) {
        auto it = find(node->children.begin(), node->children.end(), child);
        if (it != node->children.end()) {
            node->children.erase(it);
        }
        delete child;
    }
}

void compressAST(Node* node) {
    if (!node) return;

    for (auto* child : node->children) {
        compressAST(child);
    }

    node->children.erase(
        remove_if(node->children.begin(), node->children.end(),
                  [](Node* child) { return child->value.empty(); }),
        node->children.end());

    if (node->children.empty() && 
        (node->tokenclass == "(" || node->tokenclass == ")" ||
         node->tokenclass == ";" || node->tokenclass == "," || 
         node->tokenclass == "{" || node->tokenclass == "}" )) {
        node->value = ""; 
        return;
    }

    if (node->children.empty() && !node->terminal) {
        node->value = ""; 
        return;
    }

    if (node->children.size() == 1) {
        Node* child = node->children[0];
        node->tokenclass = child->tokenclass;
        node->value = child->value;
        node->children = child->children;
        delete child;
    }
}

void generateDotFileAST(Node* root, const string& filename) {
    ofstream dotFile(filename);
    dotFile << "digraph AST {\n";
    dotFile << "    node [shape=ellipse];\n";

    int nodeId = 0;
    map<Node*, int> nodeIds;

    function<void(Node*)> dfs = [&](Node* node) {
        if (!node) return;
        int currentId = nodeId++;
        nodeIds[node] = currentId;
        dotFile << "    " << currentId << " [label=\"" << escapeString(node->value) << "\"];\n";
        for (auto* child : node->children) {
            dfs(child);
            dotFile << "    " << currentId << " -> " << nodeIds[child] << ";\n";
        }
    };

    dfs(root);
    dotFile << "}\n";
    dotFile.close();
}

void generateDotFileCST(Node* root, const string& filename) {
    ofstream dotFile(filename);
    dotFile << "digraph CST {\n";
    dotFile << "    node [shape=ellipse];\n";

    int nodeId = 0;
    map<Node*, int> nodeIds;

    function<void(Node*)> dfs = [&](Node* node) {
        if (!node) return;
        int currentId = nodeId++;
        nodeIds[node] = currentId;
        string outputstring = node->tokenclass;
        if (useUpperCase) {
            if (lowerToken2UpperToken.find(node->tokenclass) != lowerToken2UpperToken.end()) {
                outputstring = lowerToken2UpperToken[node->tokenclass];
            }
        }
        dotFile << "    " << currentId << " [label=\"" << outputstring << "\"];\n";
        for (auto* child : node->children) {
            dfs(child);
            dotFile << "    " << currentId << " -> " << nodeIds[child] << ";\n";
        }
    };

    dfs(root);
    dotFile << "}\n";
    dotFile.close();
}

Node* parseLL1(const vector<string>& tokens, const vector<string>& values, const Grammar& grammar) {
    stack<string> parseStack;
    parseStack.push(sentinel); // Sentinel symbol
    parseStack.push(grammar.start); // Start symbol

    vector<string> input = tokens;
    input.push_back(sentinel); // Add sentinel to input

    Node* root = new Node{grammar.start};
    stack<Node*> nodeStack;
    nodeStack.push(root);

    size_t index = 0;
    while (!parseStack.empty()) {
        string top = parseStack.top();
        parseStack.pop();

        if (top == sentinel) {
            // Pop the sentinel
            if (index < input.size() && input[index] == sentinel) {
                index++;
                continue;
            } else {
                cerr << "Error: Sentinel mismatch at position " << index << endl;
                return nullptr;
            }
        }
        

        Node* currentNode = nodeStack.top();
        nodeStack.pop();

        if (grammar.terminals.find(top) != grammar.terminals.end() || top == sentinel) {
            // Terminal or sentinel
            if (index < input.size() && top == input[index]) {
                currentNode->tokenclass = top;
                currentNode->value = values[index];
                currentNode->terminal = true;

                index++;
            } else {
                cerr << "Error: Unexpected token \"" << input[index] << "\" at position " << index << endl;
                return nullptr;
            }
        } else if (grammar.nonterminals.find(top) != grammar.nonterminals.end()) {
            // Nonterminal
            string token = input[index];
            if (transition[top].find(token) == transition[top].end() || transition[top][token].empty()) {
                cerr << "Error: No rule for \"" << top << "\" with token \"" << token << "\"" << endl;
                return nullptr;
            }

            Rule rule = transition[top][token][0]; // Use the first rule

            currentNode->tokenclass = rule.lhs;
            currentNode->value = rule.lhs;
            currentNode->terminal = false;

            for (auto it = rule.rhs.rbegin(); it != rule.rhs.rend(); ++it) {
                parseStack.push(*it);
                Node* child = new Node{*it};
                currentNode->children.push_back(child);
                nodeStack.push(child);
            }

            reverse(currentNode->children.begin(), currentNode->children.end());
        } else {
            cerr << "Error: Unknown symbol \"" << top << "\"" << endl;
            return nullptr;
        }
    }

    if (index != input.size()) {
        cerr << "Error: Input not fully consumed" << endl;
        return nullptr;
    }
    return root;
}

bool parseInput(string &inputFileName, string &cstDotFileName, string &astDotFileName) {
    ifstream inputFile(inputFileName);
    if (!inputFile) {
        cerr << "Error opening input file." << endl;
        return false;
    }
    vector<string> tokens, values;
    string token, value;
    if (useAST) {
        string line;
        while (getline(inputFile, line)) {
            size_t spacePos = line.find(' ');
            if (spacePos == string::npos) {
                cerr << "Error: Invalid input format in AST mode. Expected 'TOKEN value'." << endl;
                return false;
            }
            token = line.substr(0, spacePos);
            value = line.substr(spacePos + 1);

            if (useUpperCase) {
                token = upperToken2LowerToken[token];
            }

            tokens.push_back(token);
            values.push_back(value);
        }
    } else {
        while (inputFile >> token) {

            if (useUpperCase) {
                token = upperToken2LowerToken[token];
            }

            tokens.push_back(token);
            values.push_back(token);
        }
    }
    inputFile.close();

    Node* root = parseLL1(tokens, values, grammar);
    if (!root) {
        cerr << "Error parsing input." << endl;
        return false;
    }
 
    generateDotFileCST(root, cstDotFileName);
    if (useAST) {
        compressAST(root);
        compressAST_2(root);
        generateDotFileAST(root, astDotFileName);
    }

    return true;
}

int main(int argc, char* argv[]) {
    initTokenMaps();
    string grammarFileName = "Oat-v1-LL1-grammar.txt";
    string firstFollowFileName = "First_Follow_Sets.tsv";
    string llTableFileName = "LL1_Table.tsv";
    string inputFileName;
    string cstDotFileName = "cst.dot";
    string astDotFileName = "ast.dot";


    auto printHelp = []() {
        cout << "Usage: ./parser [input.txt] -c [dotname] -a [dotname] -e -g [grammarFileName] --sets-table [firstFollowFileName] --table [llTableFileName] -h\n";
        cout << "Options:\n";
        cout << "  -c [dotname]           Specify output DOT file name (default: cst.dot)\n";
        cout << "  -a [dotname]           Enable AST and specify output AST file name\n";
        cout << "  -e                     Use uppercase token names like Assignment 2\n";
        cout << "  -g [grammarFileName]   Specify grammar file name (default: Oat-v1-LL1-grammar.txt)\n";
        cout << "  --sets-table [file]    Specify First/Follow sets output file (default: First_Follow_Sets.tsv)\n";
        cout << "  --table [file]         Specify LL(1) table output file (default: LL1_Table.tsv)\n";
        cout << "  -h                     Show this help message\n";
    };


    for (int i = 1; i < argc; ++i) {
        string arg = argv[i];
        if (arg == "-c" && i + 1 < argc) {
            cstDotFileName = argv[++i];
        } else if (arg == "-a" && i + 1 < argc) {
            astDotFileName = argv[++i];
            useAST = true;
        } else if (arg == "-e") {
            useUpperCase = true;
        } else if (arg == "-g" && i + 1 < argc) {
            grammarFileName = argv[++i];
        } else if (arg == "--sets-table" && i + 1 < argc) {
            firstFollowFileName = argv[++i];
        } else if (arg == "--table" && i + 1 < argc) {
            llTableFileName = argv[++i];
        } else if (arg == "-h") {
            printHelp();
            return 0;
        } else if (inputFileName.empty()) {
            inputFileName = arg;
        } else {
            cerr << "Error: Unknown argument \"" << arg << "\"\n";
            printHelp();
            return 1;
        }
    }

    if (inputFileName.empty()) {
        cerr << "Error: Input file not specified.\n";
        printHelp();
        return 1;
    }

    vector<Rule> rules;
    set<string> nonterminals, terminals;
    string start;
    if(!parseGrammar(grammarFileName, rules, nonterminals, terminals, start)) return 1;

    grammar = {rules, terminals, nonterminals, start};
    computeLL1Tables(grammar);
    displayTables(firstFollowFileName,llTableFileName);

    cout << "Tables written to "<<firstFollowFileName<<" and "<<llTableFileName<< endl;

    if (!parseInput(inputFileName, cstDotFileName, astDotFileName)) {
        cerr << "Error parsing input file." << endl;
        return 1;
    }
    cout << "CST written to "<< cstDotFileName << endl;

    if (useAST) {
        cout << "AST written to "<< astDotFileName << endl;
    }
    return 0;
}