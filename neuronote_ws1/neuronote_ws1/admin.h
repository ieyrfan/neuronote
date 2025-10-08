#ifndef ADMIN_H
#define ADMIN_H

#include "Database.h"
#include <string>
#include <memory>

class Admin {
private:
    std::shared_ptr<sql::Connection> con;

public:
    Admin();
    bool adminLogin(const std::string& email, const std::string& password);
    bool viewUserDashboard(int user_id);
    bool deleteUser(int user_id);
};

#endif