#include "User.h"
#include <memory>
#include <iostream>
#include <regex>

User::User() {
    con = connectDB();
}

bool User::login(const std::string& matric_no, const std::string& password, bool& isAdmin, int& userId) {
    if (!con) return false;
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "SELECT user_id FROM users WHERE matric_no = ? AND password = ?"
        ));
        pstmt->setString(1, matric_no);
        pstmt->setString(2, password);
        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());

        if (res->next()) {
            userId = res->getInt("user_id");

            // Check if user is admin
            std::unique_ptr<sql::PreparedStatement> adminStmt(con->prepareStatement(
                "SELECT admin_id FROM admins WHERE email = (SELECT email FROM users WHERE user_id = ?)"
            ));
            adminStmt->setInt(1, userId);
            std::unique_ptr<sql::ResultSet> adminRes(adminStmt->executeQuery());
            isAdmin = adminRes->next();

            return true;
        }
        return false;
    }
    catch (sql::SQLException& e) {
        std::cerr << "Login error: " << e.what() << std::endl;
        return false;
    }
}

bool User::registerUser(const std::string& matric_no, const std::string& email, const std::string& password, const std::string& full_name, bool isAdmin) {
    if (!con) return false;
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "INSERT INTO users (matric_no, email, password, full_name) VALUES (?, ?, ?, ?)"
        ));
        pstmt->setString(1, matric_no);
        pstmt->setString(2, email);
        pstmt->setString(3, password);
        pstmt->setString(4, full_name);
        pstmt->execute();

        if (isAdmin) {
            std::unique_ptr<sql::PreparedStatement> adminPstmt(con->prepareStatement(
                "INSERT INTO admins (email, password) VALUES (?, ?)"
            ));
            adminPstmt->setString(1, email);
            adminPstmt->setString(2, password);
            adminPstmt->execute();
        }
        return true;
    }
    catch (sql::SQLException& e) {
        std::cerr << "Registration error: " << e.what() << std::endl;
        return false;
    }
}

std::string User::getUserName(int user_id) {
    if (!con) return "";
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "SELECT full_name FROM users WHERE user_id = ?"
        ));
        pstmt->setInt(1, user_id);
        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());
        if (res->next()) {
            return res->getString("full_name");
        }
        return "";
    }
    catch (sql::SQLException& e) {
        std::cerr << "Error fetching user name: " << e.what() << std::endl;
        return "";
    }
}

bool User::updateUser(int user_id, const std::string& matric_no, const std::string& email, const std::string& password, const std::string& full_name) {
    if (!con) return false;
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "UPDATE users SET matric_no = ?, email = ?, password = ?, full_name = ? WHERE user_id = ?"
        ));
        pstmt->setString(1, matric_no);
        pstmt->setString(2, email);
        pstmt->setString(3, password);
        pstmt->setString(4, full_name);
        pstmt->setInt(5, user_id);
        int rowsAffected = pstmt->executeUpdate();
        return rowsAffected > 0;
    }
    catch (sql::SQLException& e) {
        std::cerr << "Error updating user: " << e.what() << std::endl;
        return false;
    }
}

bool User::updateUserField(int user_id, const std::string& field, const std::string& value) {
    if (!con) return false;

    try {
        std::string query = "UPDATE users SET " + field + " = ? WHERE user_id = ?";
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(query));
        pstmt->setString(1, value);
        pstmt->setInt(2, user_id);
        int rowsAffected = pstmt->executeUpdate();
        return rowsAffected > 0;
    }
    catch (sql::SQLException& e) {
        std::cerr << "Error updating user " << field << ": " << e.what() << std::endl;
        return false;
    }
}

bool User::deleteUser(int user_id) {
    if (!con) return false;
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "DELETE FROM users WHERE user_id = ?"
        ));
        pstmt->setInt(1, user_id);
        int rowsAffected = pstmt->executeUpdate();
        return rowsAffected > 0;
    }
    catch (sql::SQLException& e) {
        std::cerr << "Error deleting user: " << e.what() << std::endl;
        return false;
    }
}

bool User::validatePassword(const std::string& password) {
    if (password.length() < 6) return false;

    bool hasUpper = false, hasLower = false, hasDigit = false, hasSpecial = false;
    const std::string specialChars = "!@#$%^&*";

    for (char c : password) {
        if (std::isupper(c)) hasUpper = true;
        if (std::islower(c)) hasLower = true;
        if (std::isdigit(c)) hasDigit = true;
        if (specialChars.find(c) != std::string::npos) hasSpecial = true;
    }

    return hasUpper && hasLower && hasDigit && hasSpecial;
}

bool User::validateEmail(const std::string& email) {
    std::regex pattern(R"(^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,}$)");
    return std::regex_match(email, pattern);
}

void User::getAllUsers(int* userIds, std::string* userNames, int& count, const int maxSize) {
    if (!con) {
        count = 0;
        return;
    }
    count = 0;
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "SELECT user_id, full_name, email, matric_no FROM users ORDER BY user_id"
        ));
        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());
        while (res->next() && count < maxSize) {
            userIds[count] = res->getInt("user_id");
            userNames[count] = res->getString("full_name") + " (" + res->getString("email") + ")";
            count++;
        }
    }
    catch (sql::SQLException& e) {
        std::cerr << "Error fetching all users: " << e.what() << std::endl;
        count = 0;
    }
}

bool User::userExists(int user_id) {
    if (!con) return false;
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "SELECT COUNT(*) as count FROM users WHERE user_id = ?"
        ));
        pstmt->setInt(1, user_id);
        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());
        if (res->next()) {
            return res->getInt("count") > 0;
        }
        return false;
    }
    catch (sql::SQLException& e) {
        std::cerr << "Error checking user existence: " << e.what() << std::endl;
        return false;
    }
}

std::string User::getUserInfo(int user_id) {
    if (!con) return "Database connection failed";
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "SELECT user_id, matric_no, email, full_name FROM users WHERE user_id = ?"
        ));
        pstmt->setInt(1, user_id);
        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());
        if (res->next()) {
            std::string info = "ID: " + std::to_string(res->getInt("user_id")) +
                " | Matric: " + res->getString("matric_no") +
                " | Email: " + res->getString("email") +
                " | Name: " + res->getString("full_name");
            return info;
        }
        return "User not found";
    }
    catch (sql::SQLException& e) {
        return "Error retrieving user info: " + std::string(e.what());
    }
}

std::string User::getUserDetails(int user_id) {
    if (!con) return "Database connection failed";
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "SELECT user_id, matric_no, email, full_name, created_at FROM users WHERE user_id = ?"
        ));
        pstmt->setInt(1, user_id);
        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());
        if (res->next()) {
            std::string details = "\nStudent Details:\n"
                "ID: " + std::to_string(res->getInt("user_id")) + "\n" +
                "Matric No: " + res->getString("matric_no") + "\n" +
                "Email: " + res->getString("email") + "\n" +
                "Full Name: " + res->getString("full_name") + "\n";

            // Check if created_at column exists and add it if available
            try {
                details += "Registered Date: " + res->getString("created_at");
            }
            catch (sql::SQLException&) {
                // Column doesn't exist, skip it
            }

            return details;
        }
        return "Student not found";
    }
    catch (sql::SQLException& e) {
        return "Error retrieving student details: " + std::string(e.what());
    }
}