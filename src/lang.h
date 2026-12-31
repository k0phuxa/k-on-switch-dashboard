#pragma once
// Languages of the menu. The key is the English string from the code, translations are in lang/<code>.json (and /switch/keion-room/lang/ on the card).
#include <string>
#include <vector>
const char*tr(const char*s);   // the translation, or the string itself; the pointer stays valid forever
const std::string&trs(const std::string&s);                 // the same for a whole string: called by text(), textW() and fit()
struct LangInfo{std::string code,name;};
const std::vector<LangInfo>&langList();const std::string&langCode();bool langSet(const std::string&code);bool langOne();   // langOne: the language has two numbers (1 game, 2 games)
void langInit();
