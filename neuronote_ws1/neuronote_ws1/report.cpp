#include "Report.h"
#include <memory>
#include <iostream>
#include <sstream>

Report::Report() {
    con = connectDB();
}

bool Report::generateWeeklyReport(int user_id, const std::string& week_start_date) {
    if (!con) return false;
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "INSERT INTO weekly_reports (user_id, week_start_date, week_end_date, avg_mood_score, avg_energy_score, avg_focus_score, summary) "
            "VALUES (?, ?, DATE_ADD(?, INTERVAL 6 DAY), 0, 0, 0, 'Auto-generated report')"
        ));
        pstmt->setInt(1, user_id);
        pstmt->setString(2, week_start_date);
        pstmt->setString(3, week_start_date);
        pstmt->execute();
        return true;
    }
    catch (sql::SQLException& e) {
        std::cerr << "Error generating report: " << e.what() << std::endl;
        return false;
    }
}

std::string Report::viewReport(int user_id, const std::string& week_start_date) {
    if (!con) return "Database connection failed.";
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "SELECT * FROM weekly_reports WHERE user_id = ? AND week_start_date = ?"
        ));
        pstmt->setInt(1, user_id);
        pstmt->setString(2, week_start_date);
        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());
        if (res->next()) {
            std::ostringstream oss;
            oss << "Report ID: " << res->getInt("report_id")
                << ", Week: " << res->getString("week_start_date")
                << " to " << res->getString("week_end_date")
                << ", Summary: " << res->getString("summary");
            return oss.str();
        }
        return "No report found for the specified week.";
    }
    catch (sql::SQLException& e) {
        std::cerr << "Error viewing report: " << e.what() << std::endl;
        return "Error retrieving report.";
    }
}

bool Report::updateReport(int report_id, double avg_mood_score, double avg_energy_score, double avg_focus_score, const std::string& summary) {
    if (!con) return false;
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "UPDATE weekly_reports SET avg_mood_score = ?, avg_energy_score = ?, avg_focus_score = ?, summary = ? WHERE report_id = ?"
        ));
        pstmt->setDouble(1, avg_mood_score);
        pstmt->setDouble(2, avg_energy_score);
        pstmt->setDouble(3, avg_focus_score);
        pstmt->setString(4, summary);
        pstmt->setInt(5, report_id);
        int rowsAffected = pstmt->executeUpdate();
        return rowsAffected > 0;
    }
    catch (sql::SQLException& e) {
        std::cerr << "Error updating report: " << e.what() << std::endl;
        return false;
    }
}

bool Report::deleteReport(int report_id) {
    if (!con) return false;
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "DELETE FROM weekly_reports WHERE report_id = ?"
        ));
        pstmt->setInt(1, report_id);
        int rowsAffected = pstmt->executeUpdate();
        return rowsAffected > 0;
    }
    catch (sql::SQLException& e) {
        std::cerr << "Error deleting report: " << e.what() << std::endl;
        return false;
    }
}