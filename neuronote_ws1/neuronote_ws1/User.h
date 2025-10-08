#ifndef USER_H
#define USER_H

#include "Database.h"
#include <string>
#include <memory>

class User {
private:
    std::shared_ptr<sql::Connection> con;

public:
    User();
    bool login(const std::string& matric_no, const std::string& password, bool& isAdmin, int& userId);
    bool registerUser(const std::string& matric_no, const std::string& email, const std::string& password, const std::string& full_name, bool isAdmin = false);
    std::string getUserName(int user_id);
    bool updateUser(int user_id, const std::string& matric_no, const std::string& email, const std::string& password, const std::string& full_name);
    bool updateUserField(int user_id, const std::string& field, const std::string& value);
    bool deleteUser(int user_id);
    static bool validatePassword(const std::string& password);
    static bool validateEmail(const std::string& email);
    void getAllUsers(int* userIds, std::string* userNames, int& count, const int maxSize);
    bool userExists(int user_id);
    std::string getUserInfo(int user_id);
    std::string getUserDetails(int user_id);
};

#endif