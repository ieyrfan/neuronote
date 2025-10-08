#include "Admin.h"
#include <memory>
#include <iostream>

Admin::Admin() {
    con = connectDB();
}

bool Admin::adminLogin(const std::string& email, const std::string& password) {
    if (!con) return false;
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "SELECT admin_id FROM admins WHERE email = ? AND password = ?"
        ));
        pstmt->setString(1, email);
        pstmt->setString(2, password);
        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());
        return res->next();
    }
    catch (sql::SQLException& e) {
        std::cerr << "Admin login error: " << e.what() << std::endl;
        return false;
    }
}

bool Admin::viewUserDashboard(int user_id) {
    if (!con) return false;
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "SELECT full_name, email FROM users WHERE user_id = ?"
        ));
        pstmt->setInt(1, user_id);
        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());
        if (res->next()) {
            std::cout << "\n=== User Dashboard ===\n"
                << "User ID: " << user_id << "\n"
                << "Full Name: " << res->getString("full_name") << "\n"
                << "Email: " << res->getString("email") << "\n";
            return true;
        }
        std::cout << "No user found with ID: " << user_id << "\n";
        return false;
    }
    catch (sql::SQLException& e) {
        std::cerr << "Error viewing user dashboard: " << e.what() << std::endl;
        return false;
    }
}

bool Admin::deleteUser(int user_id) {
    if (!con) return false;
    try {
        // Delete user's logs first to maintain referential integrity
        std::unique_ptr<sql::PreparedStatement> deleteLogsStmt(con->prepareStatement(
            "DELETE FROM mood_energy_logs WHERE user_id = ?"
        ));
        deleteLogsStmt->setInt(1, user_id);
        deleteLogsStmt->execute();

        std::unique_ptr<sql::PreparedStatement> deleteFocusStmt(con->prepareStatement(
            "DELETE FROM focus_logs WHERE user_id = ?"
        ));
        deleteFocusStmt->setInt(1, user_id);
        deleteFocusStmt->execute();

        std::unique_ptr<sql::PreparedStatement> deleteReportsStmt(con->prepareStatement(
            "DELETE FROM weekly_reports WHERE user_id = ?"
        ));
        deleteReportsStmt->setInt(1, user_id);
        deleteReportsStmt->execute();

        // Now delete the user
        std::unique_ptr<sql::PreparedStatement> deleteUserStmt(con->prepareStatement(
            "DELETE FROM users WHERE user_id = ?"
        ));
        deleteUserStmt->setInt(1, user_id);
        int rowsAffected = deleteUserStmt->executeUpdate();
        return rowsAffected > 0;
    }
    catch (sql::SQLException& e) {
        std::cerr << "Error deleting user: " << e.what() << std::endl;
        return false;
    }
}