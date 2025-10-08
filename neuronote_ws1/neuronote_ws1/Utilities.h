#ifndef UTILITIES_H
#define UTILITIES_H

#include <string>

void clearScreen();
std::string getInput(const std::string& prompt);
bool isValidNumber(const std::string& str);
bool isValidEmail(const std::string& email);
bool isValidPassword(const std::string& password);

#endif