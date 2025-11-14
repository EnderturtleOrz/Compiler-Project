/**
 * --------------------------------------
 * CUHK-SZ CSC4180: Compiler Construction
 * Assignment 2: Oat v.1 Scanner
 * --------------------------------------
 * Author: Mr.Liu Yuxuan
 * Position: Teaching Assisant
 * Date: February 27th, 2024
 * Email: yuxuanliu1@link.cuhk.edu.cn
 * 
 * File: scanner.cpp
 * ------------------------------------------------------------
 * This file implements scanner function defined in scanner.hpp
 */

#include "scanner.hpp"
#include "tokens.hpp"

std::map<std::string, TokenClass> token_map;
std::map<std::string, TokenClass> token_map_start_with;

DFA::~DFA() {
    for (auto state : states) {
        state->transition.clear();
        delete state;
    }
}

void DFA::print() {
    printf("DFA:\n");
    for (auto state : states)
        state->print();
}

/**
 * Epsilon NFA
 * (Start) -[EPSILON]-> (End)
 */
NFA::NFA() {
    start = new State();
    end = new State();
    start->transition[EPSILON] = {end};
}

/**
 * NFA for a single character
 * (Start) -[c]-> (End)
 * It acts as the unit of operations like union, concat, and kleene star
 * @param c: a single char for NFA
 * @return NFA with only one char
 */
NFA::NFA(char c) {
    start = new State();
    end = new State();
    start->transition[c] = {end};
}

NFA::~NFA() {
    for (auto state : iter_states()) {
        state->transition.clear();
        delete state;
    }
}

/**
 * Concat a string of char
 * Start from the NFA of the first char, then merge all following char NFAs
 * @param str: input string`
 * @return
 */
NFA* NFA::from_string(std::string str) {
    if (str.empty()) return nullptr;
    NFA* nfa = new NFA(str[0]);
    for (int i = 1; i < str.size(); i++) {
        NFA* char_nfa = new NFA(str[i]);
        nfa->concat(char_nfa);
    }
    return nfa;
}

/**
 * RegExp: [a-zA-Z]
 * @return
 */
NFA* NFA::from_letter() {
    NFA* nfa = new NFA('a');
    for (char c = 'a' + 1; c <= 'z'; c++) {
        nfa->set_union(new NFA(c));
    }
    for (char c = 'A'; c <= 'Z'; c++) {
        nfa->set_union(new NFA(c));
    }
    return nfa;
}

/**
 * RegExp: [0-9]
 * @return
 */
NFA* NFA::from_digit() {
    NFA* nfa = new NFA('0');
    for (char c = '0' + 1; c <= '9'; c++) {
        nfa->set_union(new NFA(c));
    }
    return nfa;
}

/**
 * NFA for any char (ASCII 0-127)
 */
NFA* NFA::from_any_char() {
    NFA* nfa = new NFA('\0');
    // Note if directly use char, when it goes to 127, it will be overflowed to -128
    // So the loop will be infinite
    for (unsigned char c = 1; c <= 127; c++) {
        nfa->set_union(new NFA(c));
    }
    return nfa;
}

/**
 * Concatanat two NFAs
 * @param from: NFA pointer to be concated after the current NFA
 * @return: this -> from
 */
void NFA::concat(NFA* from) {
    end->transition[EPSILON].insert(from->start);
    end = from->end;
}

/**
 * Set Union with another NFA
 * @param
 */
void NFA::set_union(NFA* from) {
    start->transition[EPSILON].insert(from->start);
    from->end->transition[EPSILON].insert(end);
}

/**
 * Set Union with a set of NFAs
 */
void NFA::set_union(std::set<NFA*> set) {
    for (auto nfa : set) {
        set_union(nfa);
    }
}

/**
 * Kleene Star Operation
 */
void NFA::kleene_star() {
    start->transition[EPSILON].insert(end);
    end->transition[EPSILON].insert(start);
}

/**
 * Determinize NFA to DFA by subset construction
 * @return DFA
 */
 DFA* NFA::to_DFA() {
    DFA* dfa = new DFA();

    std::map<std::set<State*>, DFA::State*> state_map;
    std::queue<std::set<State*>> state_queue;

    // Initially, epsilon-closure(s0) is the only state in Dstates and it is unmarked
    auto start_closure = epsilon_closure(start);
    DFA::State* dfa_start = new DFA::State();
    dfa->states.push_back(dfa_start);
    state_map[start_closure] = dfa_start;
    state_queue.push(start_closure);

    while (!state_queue.empty()) {
        // Get an unmarked state T from Dstates
        auto current_closure = state_queue.front();
        state_queue.pop();
        auto current_dfa_state = state_map[current_closure];

        // For each input symbol c in alphabet
        for (unsigned char c = 0; c <= 127; c++) {
            auto next_closure = move(current_closure, c);
            if (next_closure.empty()) continue;

            // Compute epsilon-closure(next)
            std::set<State*> next_closure_with_epsilon;
            for (auto state : next_closure) {
                auto closure = epsilon_closure(state);
                next_closure_with_epsilon.insert(closure.begin(), closure.end());
            }

            // If epsilon-closure(next) is not in Dstates
            if (state_map.find(next_closure_with_epsilon) == state_map.end()) {
                DFA::State* next_dfa_state = new DFA::State();
                dfa->states.push_back(next_dfa_state);
                state_map[next_closure_with_epsilon] = next_dfa_state;
                state_queue.push(next_closure_with_epsilon);
            }

            // Add a transition on c from T to epsilon-closure(next)
            current_dfa_state->transition[c] = state_map[next_closure_with_epsilon];
        }

        // Mark the DFA state as accepting if any NFA state in the closure is accepting
        DFA::State* accepting_state = nullptr;
        unsigned int highest_precedence = 0;
        for (auto state : current_closure) {
            if (state->accepted && (!accepting_state || state->precedence > highest_precedence)) {
                accepting_state = current_dfa_state;
                highest_precedence = state->precedence;
                current_dfa_state->accepted = true;
                current_dfa_state->token_class = state->token_class;
            }
        }
    }
    return dfa;
}

NFA* NFA::reverse_dfa(DFA * dfa) {
    NFA* nfa = new NFA();
    std::map<DFA::State*, NFA::State*> state_map;

    for (auto dfa_state: dfa->states) {
        state_map[dfa_state] = new NFA::State();
        state_map[dfa_state]->token_class = dfa_state->token_class;
        state_map[dfa_state]->precedence = dfa_state->precedence;
    }

    for (auto dfa_state : dfa->states) {
        if(dfa_state->accepted) {
            nfa->start->transition[EPSILON].insert(state_map[dfa_state]);
        }
    }

    state_map[dfa->states[0]] -> accepted = true;
    nfa->end = state_map[dfa->states[0]];

    for (auto dfa_state : dfa->states) {
        for (auto trans : dfa_state->transition) {
            state_map[trans.second]->transition[trans.first].insert(state_map[dfa_state]);
        }
    }
    return nfa;
}

DFA* DFA::minimize() {
    std::cerr<<"Minimize Enabled"<<std::endl;
    std::cerr<<"Number of States before Minimization: "<<states.size()<<std::endl;

    NFA* reversed_nfa = NFA::reverse_dfa(this);
    DFA* reversed_dfa = reversed_nfa->to_DFA();

    NFA* minimized_reversed_nfa = NFA::reverse_dfa(reversed_dfa);
    DFA* minimized_dfa = minimized_reversed_nfa->to_DFA();

    std::cerr<<"Number of States after Minimization: "<<minimized_dfa->states.size()<<std::endl;
    std::cerr<<"--------------------------------------------"<<std::endl;

    delete reversed_nfa;
    delete reversed_dfa;
    delete minimized_reversed_nfa;

    return minimized_dfa;
}

/**
 * Get the closure of the given Nstates set
 * It means all the Nstates can be reached with the given Nstates set without any actions
 * @param state: State* , the starting state of getting epsilon closure
 * @return {set<State&>} The closure of state
 */
std::set<NFA::State*> NFA::epsilon_closure(NFA::State* state) {
    std::set<NFA::State*> closure;
    std::queue<NFA::State*> queue;
    queue.push(state);
    closure.insert(state);
    
    while(!queue.empty()) {
        NFA::State* current = queue.front();
        queue.pop();
        for (auto neighbor : current->transition[EPSILON]) {
            if (closure.find(neighbor) == closure.end()) {
                closure.insert(neighbor);
                queue.push(neighbor);
            }
        }
    }
    return closure;
}

/**
 * Get the set of neighbor states from the closure of starting state through char c
 * @param closure
 * @param c
 * @return
 */
std::set<NFA::State*> NFA::move(std::set<NFA::State*> closure, char c) {
    std::set<NFA::State*> next_closure;
    for (auto state : closure) {
        for (auto neighbor : state->transition[c]) {
            next_closure.insert(neighbor);
        }
    }
    return next_closure;
}

void NFA::print() {
    printf("NFA:\n");
    for (auto state : iter_states())
        state->print();
}

/**
 * BFS Traversal
 */
std::vector<NFA::State*> NFA::iter_states() {
    std::vector<State*> states{};
    states.emplace_back(start);
    std::queue<State*> states_to_go{};
    states_to_go.emplace(start);
    std::set<State*> visited_states = {start};
    while(!states_to_go.empty()) {
        State* state = states_to_go.front();
        states_to_go.pop();
        for (auto trans : state->transition) {
            for (auto neighbor : trans.second) {
                if (visited_states.find(neighbor) == visited_states.end()) {
                    states_to_go.emplace(neighbor);
                    visited_states.insert(neighbor);
                    states.emplace_back(neighbor);
                }
            }
        }
    }
    return states;
}

/**
 * Constructor: Scanner
 * @usage: Scanner origin;
 *         Scanner scanner(reserved_word_strs, token_strs, reserced_word_num, token_num);
 * --------------------------------------------------------------------------------------
 * Create a Scanner object. The default constructor will not be used, and the second form
 * will create the NFA and DFA machines based on the given reserved words and tokens
 */
Scanner::Scanner() {
    nfa = new NFA();
}

TokenClass Scanner::FindTokenClass(std::string token_text) {
    if (token_map.find(token_text) != token_map.end()) {
        return token_map[token_text];
    }
    for (auto token : token_map_start_with) {
        if (token_text.find(token.first) == 0) {
            return token.second;
        }
    }
    return NONE;
}

/**
 * Given a filename of a source program, print all the tokens of it
 * @param {string} filename
 * @return 0 for success, -1 for failure
 */ 
int Scanner::scan(std::string &filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file " << filename << std::endl;
        return -1;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string input = buffer.str();
    file.close();

    DFA::State* current_state = dfa->states[0];
    std::string token_text;
    for (char c : input) {
         if (current_state->transition.find(c) != current_state->transition.end()) {
            current_state = current_state->transition[c];
            token_text += c;
        } else {
            if (current_state->accepted) {
                if (minimize) {
                    TokenClass token_class = FindTokenClass(token_text);
                    if (token_class != INVISIBLE)
                        std::cout << token_class_to_str(token_class) << " " << token_text << std::endl;
                }
                else {
                    if (current_state->token_class != INVISIBLE)
                        std::cout << token_class_to_str(current_state->token_class) << " " << token_text << std::endl;
                }
            } else {
                std::cerr << "Error: Unrecognized token " << token_text << std::endl;
                return -1;
            }
            current_state = dfa->states[0];
            token_text = "";
            if (current_state->transition.find(c) != current_state->transition.end()) {
                current_state = current_state->transition[c];
                token_text += c;
            } else {
                std::cerr << "Error: Unrecognized token " << c << std::endl;
                return -1;
            }
        }
    }

    if (current_state->accepted) {
        if (minimize) {
            TokenClass token_class = FindTokenClass(token_text);
            if (token_class != INVISIBLE)
                std::cout << token_class_to_str(token_class) << " " << token_text << std::endl;
        }
        else {
            if (current_state->token_class != INVISIBLE)
                std::cout << token_class_to_str(current_state->token_class) << " " << token_text << std::endl;
        }
    } else if (!token_text.empty()) {
        std::cerr << "Error: Unrecognized token " << token_text << std::endl;
        return -1;
    }

    return 0;
}

/**
 * Add string tokens, usually for reserved words, punctuations, and operators
 * @param token_str: exact string to match for token recognition
 * @param token_class
 * @param precedence: precedence of token, especially for operators
 * @return
 */
void Scanner::add_token(std::string token_str, TokenClass token_class, unsigned int precedence) {
    auto keyword_nfa = NFA::from_string(token_str);
    keyword_nfa->set_token_class_for_end_state(token_class, precedence);
    nfa->set_union(keyword_nfa);

    if (minimize) token_map[token_str] = token_class;
}

/**
 * Token: ID (Identifier)
 * RegExp: [a-zA-Z][a-zA-Z0-9_]*
 * @param token_class
 * @param precedence
 * @return
 */
void Scanner::add_identifier_token(TokenClass token_class, unsigned int precedence) {
    auto letter_nfa = NFA::from_letter();
    auto letter_digit_underscore_nfa = new NFA();
    letter_digit_underscore_nfa->set_union(letter_nfa);
    letter_digit_underscore_nfa->set_union(NFA::from_digit());
    letter_digit_underscore_nfa->set_union(new NFA('_'));
    letter_digit_underscore_nfa->kleene_star();
    letter_nfa->concat(letter_digit_underscore_nfa);;
    letter_nfa->set_token_class_for_end_state(token_class, precedence);
    nfa->set_union(letter_nfa);

    if (minimize) {
        for (char c = 'a'; c <= 'z'; c++) {
            std::string str = std::string(1, c);
            token_map_start_with[str] = token_class;
        }
        for (char c = 'A'; c <= 'Z'; c++) {
            std::string str = std::string(1, c);
            token_map_start_with[str] = token_class;
        }
    }
}

/**
 * Token: INTEGER
 * RegExp: [0-9]+
 * Negative integer is recognized by unary operator MINUS
 * @param token_class
 * @param precedence
 * @return
 */
void Scanner::add_integer_token(TokenClass token_class, unsigned int precedence) {
    auto digit_nfa = NFA::from_digit();
    digit_nfa->kleene_star();
    digit_nfa->set_token_class_for_end_state(token_class, precedence);
    nfa->set_union(digit_nfa);

    if (minimize) {
        for (char c = '0'; c <= '9'; c++) {
            std::string str = std::string(1, c);
            token_map_start_with[str] = token_class;
        }
    }
}

/**
 * Token Class: STRINGLITERAL
 * RegExp: "(.|")*"
 * @param token_class
 * @param precedence
 * @return
 */
void Scanner::add_string_token(TokenClass token_class, unsigned int precedence) {
    auto quote_nfa = new NFA('"');
    auto not_quote_nfa = new NFA('\0');

    for (unsigned char c = 0; c <= 127; ++c) {
        if (c != '"') {
            not_quote_nfa->set_union(new NFA(c));
        }
    }

    not_quote_nfa->set_union(NFA::from_string("\\\""));
    not_quote_nfa->kleene_star();

    quote_nfa->concat(not_quote_nfa);
    quote_nfa->concat(new NFA('"'));
    quote_nfa->set_token_class_for_end_state(token_class, precedence);
    nfa->set_union(quote_nfa);

    if (minimize) token_map_start_with["\""] = token_class;
}

/**
 * Token Class: COMMENT
 * RegExp: See report
 * @param token_class
 * @param precedence
 * @return
 */
void Scanner::add_comment_token(TokenClass token_class, unsigned int precedence) {
    // Create NFA for the starting "/*"
    auto comment_nfa = NFA::from_string("/*");

    // Create NFA for any character except '*'
    auto not_star_nfa = new NFA('\0');
    for (unsigned char c = 0; c <= 127; ++c) {
        if (c != '*') {
            not_star_nfa->set_union(new NFA(c));
        }
    }
    not_star_nfa->set_union(new NFA('/'));

    auto star_nfa = new NFA('*');

    auto not_star_and_slash_nfa = new NFA('\0');
    for (unsigned char c = 0; c <= 127; ++c) {
        if (c != '*' && c != '/') {
            not_star_and_slash_nfa->set_union(new NFA(c));
        }
    }

    star_nfa->concat(not_star_and_slash_nfa);

    star_nfa->set_union(not_star_nfa);
    star_nfa->kleene_star();

    comment_nfa->concat(star_nfa);
    comment_nfa->concat(NFA::from_string("*/"));

    comment_nfa->set_token_class_for_end_state(token_class, precedence);
    nfa->set_union(comment_nfa);

    if (minimize) token_map_start_with["/*"] = token_class;
}

/**
 * Filter whitespace and other invisible characters
 * RegExp: \s
*/

void Scanner::add_invisible_token(TokenClass token_class, unsigned int precedence) {
    auto invisible_nfa = new NFA(' ');
    invisible_nfa->set_union(new NFA('\t'));
    invisible_nfa->set_union(new NFA('\n'));
    invisible_nfa->set_union(new NFA('\r'));

    invisible_nfa->kleene_star();
    invisible_nfa->set_token_class_for_end_state(token_class, precedence);

    nfa->set_union(invisible_nfa);

    if (minimize) {
        token_map_start_with[" "] = token_class;
        token_map_start_with["\t"] = token_class;
        token_map_start_with["\n"] = token_class;
        token_map_start_with["\r"] = token_class;
    }
}