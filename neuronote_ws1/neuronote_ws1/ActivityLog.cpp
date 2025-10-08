#include "ActivityLog.h"
#include <memory>
#include <iostream>

ActivityLog::ActivityLog() {
    con = connectDB();
}

bool ActivityLog::logMoodEnergy(int user_id, int mood_score, int energy_score, const std::string& notes) {
    if (!con) return false;
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "INSERT INTO mood_energy_logs (user_id, log_date, mood_score, energy_score, notes) VALUES (?, CURDATE(), ?, ?, ?)"
        ));
        pstmt->setInt(1, user_id);
        pstmt->setInt(2, mood_score);
        pstmt->setInt(3, energy_score);
        pstmt->setString(4, notes);
        pstmt->execute();
        return true;
    }
    catch (sql::SQLException& e) {
        std::cerr << "Error logging mood/energy: " << e.what() << std::endl;
        return false;
    }
}

bool ActivityLog::updateMoodEnergy(int log_id, int mood_score, int energy_score, const std::string& notes) {
    if (!con) return false;
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "UPDATE mood_energy_logs SET mood_score = ?, energy_score = ?, notes = ? WHERE log_id = ?"
        ));
        pstmt->setInt(1, mood_score);
        pstmt->setInt(2, energy_score);
        pstmt->setString(3, notes);
        pstmt->setInt(4, log_id);
        int rowsAffected = pstmt->executeUpdate();
        return rowsAffected > 0;
    }
    catch (sql::SQLException& e) {
        std::cerr << "Error updating mood/energy: " << e.what() << std::endl;
        return false;
    }
}

bool ActivityLog::deleteMoodEnergy(int log_id) {
    if (!con) return false;
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "DELETE FROM mood_energy_logs WHERE log_id = ?"
        ));
        pstmt->setInt(1, log_id);
        int rowsAffected = pstmt->executeUpdate();
        return rowsAffected > 0;
    }
    catch (sql::SQLException& e) {
        std::cerr << "Error deleting mood/energy: " << e.what() << std::endl;
        return false;
    }
}

bool ActivityLog::logFocus(int user_id, int focus_score, const std::string& task_description, int duration_minutes) {
    if (!con) return false;
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "INSERT INTO focus_logs (user_id, log_date, focus_score, task_description, duration_minutes) VALUES (?, CURDATE(), ?, ?, ?)"
        ));
        pstmt->setInt(1, user_id);
        pstmt->setInt(2, focus_score);
        pstmt->setString(3, task_description);
        pstmt->setInt(4, duration_minutes);
        pstmt->execute();
        return true;
    }
    catch (sql::SQLException& e) {
        std::cerr << "Error logging focus: " << e.what() << std::endl;
        return false;
    }
}

bool ActivityLog::updateFocus(int focus_id, int focus_score, const std::string& task_description, int duration_minutes) {
    if (!con) return false;
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "UPDATE focus_logs SET focus_score = ?, task_description = ?, duration_minutes = ? WHERE focus_id = ?"
        ));
        pstmt->setInt(1, focus_score);
        pstmt->setString(2, task_description);
        pstmt->setInt(3, duration_minutes);
        pstmt->setInt(4, focus_id);
        int rowsAffected = pstmt->executeUpdate();
        return rowsAffected > 0;
    }
    catch (sql::SQLException& e) {
        std::cerr << "Error updating focus: " << e.what() << std::endl;
        return false;
    }
}

bool ActivityLog::deleteFocus(int focus_id) {
    if (!con) return false;
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "DELETE FROM focus_logs WHERE focus_id = ?"
        ));
        pstmt->setInt(1, focus_id);
        int rowsAffected = pstmt->executeUpdate();
        return rowsAffected > 0;
    }
    catch (sql::SQLException& e) {
        std::cerr << "Error deleting focus: " << e.what() << std::endl;
        return false;
    }
}