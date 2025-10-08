#include "Database.h"
#include "User.h"
#include "ActivityLog.h"
#include "Report.h"
#include "Admin.h"
#include "Utilities.h"
#include <iostream>
#include <string>
#include <iomanip>
#include <vector>
#include <limits>
#include <algorithm>
#include <chrono>
#include <ctime>

#ifdef _WIN32
#include <windows.h>
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

// Function to get hidden input (password)
std::string getHiddenInput(const std::string& prompt) {
    std::string input;
    std::cout << prompt;
    std::cout.flush();

#ifdef _WIN32
    char ch;
    while ((ch = _getch()) != '\r') {
        if (ch == '\b') {
            if (!input.empty()) {
                std::cout << "\b \b";
                input.pop_back();
            }
        }
        else {
            std::cout << '*';
            input.push_back(ch);
        }
    }
    std::cout << std::endl;
#else
    termios oldt;
    tcgetattr(STDIN_FILENO, &oldt);
    termios newt = oldt;
    newt.c_lflag &= ~ECHO;
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    std::getline(std::cin, input);

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    std::cout << std::endl;
#endif

    return input;
}

// Color functions for Windows
void setColor(int color) {
#ifdef _WIN32
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
#endif
}

void resetColor() {
#ifdef _WIN32
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), 7);
#endif
}

// Header and menu functions with clean UI
void printHeader(const std::string& title) {
    std::cout << "\n";
    setColor(11);
    std::cout << "==============================================================\n";
    std::cout << "                   " << title << "\n";
    std::cout << "==============================================================\n";
    resetColor();
}

void printMenu(const std::vector<std::string>& options) {
    std::cout << "\n";
    setColor(3);
    std::cout << "--------------------------------------------------------------\n";
    for (size_t i = 0; i < options.size(); i++) {
        std::cout << " " << (i + 1) << ". " << options[i] << "\n";
    }
    std::cout << "--------------------------------------------------------------\n";
    resetColor();
}

// Message functions
void showSuccess(const std::string& message) {
    setColor(10);
    std::cout << "SUCCESS: " << message << "\n";
    resetColor();
}

void showError(const std::string& message) {
    setColor(12);
    std::cout << "ERROR: " << message << "\n";
    resetColor();
}

void showInfo(const std::string& message) {
    setColor(11);
    std::cout << "" << message << "\n";
    resetColor();
}

void showWarning(const std::string& message) {
    setColor(14);
    std::cout << "WARNING: " << message << "\n";
    resetColor();
}

void loadingAnimation(const std::string& message) {
    std::cout << "\n";
    setColor(10);
    std::cout << message;
    for (int i = 0; i < 3; i++) {
#ifdef _WIN32
        Sleep(300);
#else
        usleep(300000);
#endif
        std::cout << ".";
    }
    std::cout << "\n";
    resetColor();
}

// Mental health assessment function
std::string getMentalHealthAssessment(double avgMood, double avgEnergy) {
    if (avgMood < 5.0 || avgEnergy < 5.0) {
        return "CRITICAL - User shows signs of depression and low energy. "
            "Immediate referral to UTEM Counseling Center or hospital mental health department is recommended.";
    }
    else if (avgMood < 7.0 || avgEnergy < 7.0) {
        return "NEEDS ATTENTION - User is experiencing some difficulties. "
            "Recommend regular check-ins and monitoring. Consider suggesting UTEM counseling services.";
    }
    else if (avgMood >= 7.0 && avgEnergy >= 7.0) {
        return "GOOD - User is in good mental state with positive mood and energy levels.";
    }
    else {
        return "NEUTRAL - User is in stable condition but could benefit from improved mental wellness activities.";
    }
}

// View mood and energy logs with better formatting
void viewMoodEnergyLogs(ActivityLog& activityLog, int userId, bool isAdmin = false, const std::string& startDate = "", const std::string& endDate = "") {
    auto con = connectDB();
    if (!con) {
        showError("Database connection failed");
        return;
    }

    try {
        std::string query = "SELECT * FROM mood_energy_logs WHERE user_id = ? ";

        // Add date range filter if provided
        if (!startDate.empty() && !endDate.empty()) {
            query += "AND log_date BETWEEN ? AND ? ";
        }

        query += "ORDER BY log_date DESC LIMIT 50";

        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(query));
        pstmt->setInt(1, userId);

        // Bind date parameters if provided
        int paramIndex = 2;
        if (!startDate.empty() && !endDate.empty()) {
            pstmt->setString(paramIndex++, startDate);
            pstmt->setString(paramIndex++, endDate);
        }

        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());

        std::cout << "\n";
        setColor(14);
        std::cout << "MOOD/ENERGY LOGS:\n";
        resetColor();

        // Use setw for proper column alignment
        if (isAdmin) std::cout << std::left << std::setw(6) << "UserID";
        std::cout << std::left
            << std::setw(6) << "LogID"
            << std::setw(12) << "Date"
            << std::setw(6) << "Mood"
            << std::setw(8) << "Energy"
            << "Notes" << "\n";

        setColor(3);
        std::cout << "================================================================================\n";
        resetColor();

        bool hasLogs = false;
        while (res->next()) {
            hasLogs = true;
            if (isAdmin) std::cout << std::left << std::setw(6) << res->getInt("user_id");

            std::string notes = res->getString("notes");
            // Display with proper column alignment
            std::cout << std::left
                << std::setw(6) << res->getInt("log_id")
                << std::setw(12) << res->getString("log_date")
                << std::setw(6) << res->getInt("mood_score")
                << std::setw(8) << res->getInt("energy_score")
                << notes << "\n";
        }

        if (!hasLogs) {
            showInfo("No mood/energy logs found for the selected date range");
        }
    }
    catch (sql::SQLException& e) {
        showError("Error fetching logs: " + std::string(e.what()));
    }
}

// View focus logs with better formatting
void viewFocusLogs(ActivityLog& activityLog, int userId, bool isAdmin = false, const std::string& startDate = "", const std::string& endDate = "") {
    auto con = connectDB();
    if (!con) {
        showError("Database connection failed");
        return;
    }

    try {
        std::string query = "SELECT * FROM focus_logs WHERE user_id = ? ";

        // Add date range filter if provided
        if (!startDate.empty() && !endDate.empty()) {
            query += "AND log_date BETWEEN ? AND ? ";
        }

        query += "ORDER BY log_date DESC LIMIT 50";

        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(query));
        pstmt->setInt(1, userId);

        // Bind date parameters if provided
        int paramIndex = 2;
        if (!startDate.empty() && !endDate.empty()) {
            pstmt->setString(paramIndex++, startDate);
            pstmt->setString(paramIndex++, endDate);
        }

        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());

        std::cout << "\n";
        setColor(14);
        std::cout << "FOCUS LOGS:\n";
        resetColor();

        // Use setw for proper column alignment
        if (isAdmin) std::cout << std::left << std::setw(6) << "UserID";
        std::cout << std::left
            << std::setw(8) << "FocusID"
            << std::setw(12) << "Date"
            << std::setw(6) << "Score"
            << std::setw(10) << "Duration"
            << "Task" << "\n";

        setColor(3);
        std::cout << "================================================================================\n";
        resetColor();

        bool hasLogs = false;
        while (res->next()) {
            hasLogs = true;
            if (isAdmin) std::cout << std::left << std::setw(6) << res->getInt("user_id");

            std::string task = res->getString("task_description");
            // Display with proper column alignment
            std::cout << std::left
                << std::setw(8) << res->getInt("focus_id")
                << std::setw(12) << res->getString("log_date")
                << std::setw(6) << res->getInt("focus_score")
                << std::setw(10) << (std::to_string(res->getInt("duration_minutes")) + " min")
                << task << "\n";
        }

        if (!hasLogs) {
            showInfo("No focus logs found for the selected date range");
        }
    }
    catch (sql::SQLException& e) {
        showError("Error fetching focus logs: " + std::string(e.what()));
    }
}

// View user statistics with mental health assessment
void viewUserStats(ActivityLog& activityLog, int userId, bool showAssessment = true, const std::string& startDate = "", const std::string& endDate = "") {
    auto con = connectDB();
    if (!con) {
        showError("Database connection failed");
        return;
    }

    try {
        // Get user info
        std::unique_ptr<sql::PreparedStatement> userStmt(con->prepareStatement(
            "SELECT full_name FROM users WHERE user_id = ?"
        ));
        userStmt->setInt(1, userId);
        std::unique_ptr<sql::ResultSet> userRes(userStmt->executeQuery());

        if (userRes->next()) {
            std::cout << "\n";
            setColor(14);
            std::cout << "USER STATISTICS\n";
            setColor(3);
            std::cout << "==============================================================\n";
            resetColor();
            std::cout << "User: " << userRes->getString("full_name") << " (ID: " << userId << ")\n";
        }

        // Build query with optional date range
        std::string query = "SELECT AVG(mood_score) as avg_mood, AVG(energy_score) as avg_energy, "
            "COUNT(*) as total_logs, MIN(log_date) as first_entry, MAX(log_date) as last_entry "
            "FROM mood_energy_logs WHERE user_id = ?";

        if (!startDate.empty() && !endDate.empty()) {
            query += " AND log_date BETWEEN ? AND ?";
        }

        std::unique_ptr<sql::PreparedStatement> moodStmt(con->prepareStatement(query));
        moodStmt->setInt(1, userId);

        int paramIndex = 2;
        if (!startDate.empty() && !endDate.empty()) {
            moodStmt->setString(paramIndex++, startDate);
            moodStmt->setString(paramIndex++, endDate);
        }

        std::unique_ptr<sql::ResultSet> moodRes(moodStmt->executeQuery());

        if (moodRes->next()) {
            double avgMood = moodRes->getDouble("avg_mood");
            double avgEnergy = moodRes->getDouble("avg_energy");
            int totalLogs = moodRes->getInt("total_logs");

            std::cout << "\n";
            setColor(11);
            std::cout << "MOOD/ENERGY STATISTICS:\n";
            setColor(3);
            std::cout << "--------------------------------------------------------------\n";
            resetColor();
            std::cout << "Average Mood: " << std::fixed << std::setprecision(1) << avgMood << "/10\n";
            std::cout << "Average Energy: " << avgEnergy << "/10\n";
            std::cout << "Total Entries: " << totalLogs << "\n";

            if (!moodRes->isNull("first_entry") && !moodRes->isNull("last_entry")) {
                std::cout << "Date Range: " << moodRes->getString("first_entry")
                    << " to " << moodRes->getString("last_entry") << "\n";
            }

            // Mental health assessment
            if (showAssessment) {
                std::cout << "\n";
                setColor(14);
                std::cout << "MENTAL HEALTH ASSESSMENT:\n";
                setColor(3);
                std::cout << "--------------------------------------------------------------\n";
                resetColor();

                std::string assessment = getMentalHealthAssessment(avgMood, avgEnergy);
                std::cout << assessment << "\n";

                // Show recommendations for critical cases
                if (avgMood < 5.0 || avgEnergy < 5.0) {
                    std::cout << "\n";
                    setColor(12);
                    std::cout << "RECOMMENDATIONS:\n";
                    setColor(3);
                    std::cout << "--------------------------------------------------------------\n";
                    resetColor();
                    std::cout << "1. Contact UTEM Counseling Center immediately\n";
                    std::cout << "2. Reach out to hospital mental health department\n";
                    std::cout << "3. Schedule urgent counseling session\n";
                    std::cout << "4. Provide emergency contact numbers\n";
                }
            }
        }

    }
    catch (sql::SQLException& e) {
        showError("Error fetching statistics: " + std::string(e.what()));
    }
}

// Function to update weekly averages
void updateWeeklyAverages(Report& report, ActivityLog& activityLog, int userId, const std::string& week_start);

// Function to generate weekly report
void generateWeeklyReport(Report& report, ActivityLog& activityLog, int userId) {
    clearScreen();
    printHeader("GENERATE WEEKLY REPORT");

    std::cout << "\nEnter the week start date (Monday) for the report:\n";
    std::string week_start = getInput("Week Start Date (YYYY-MM-DD): ");

    // Basic date validation
    if (week_start.length() != 10 || week_start[4] != '-' || week_start[7] != '-') {
        showError("Invalid date format. Please use YYYY-MM-DD format.");
        return;
    }

    showInfo("Generating report for week starting: " + week_start);

    loadingAnimation("Generating weekly report");
    if (report.generateWeeklyReport(userId, week_start)) {
        showSuccess("Weekly report generated successfully!");

        // Calculate and update averages
        updateWeeklyAverages(report, activityLog, userId, week_start);
    }
    else {
        showError("Failed to generate weekly report");
    }
}

// Function to update weekly averages
void updateWeeklyAverages(Report& report, ActivityLog& activityLog, int userId, const std::string& week_start) {
    auto con = connectDB();
    if (!con) return;

    try {
        // Calculate average mood and energy
        std::unique_ptr<sql::PreparedStatement> moodStmt(con->prepareStatement(
            "SELECT AVG(mood_score) as avg_mood, AVG(energy_score) as avg_energy "
            "FROM mood_energy_logs "
            "WHERE user_id = ? AND log_date BETWEEN ? AND DATE_ADD(?, INTERVAL 6 DAY)"
        ));
        moodStmt->setInt(1, userId);
        moodStmt->setString(2, week_start);
        moodStmt->setString(3, week_start);

        std::unique_ptr<sql::ResultSet> moodRes(moodStmt->executeQuery());

        double avg_mood = 0, avg_energy = 0;
        if (moodRes->next()) {
            avg_mood = moodRes->getDouble("avg_mood");
            avg_energy = moodRes->getDouble("avg_energy");
        }

        // Calculate average focus
        std::unique_ptr<sql::PreparedStatement> focusStmt(con->prepareStatement(
            "SELECT AVG(focus_score) as avg_focus "
            "FROM focus_logs "
            "WHERE user_id = ? AND log_date BETWEEN ? AND DATE_ADD(?, INTERVAL 6 DAY)"
        ));
        focusStmt->setInt(1, userId);
        focusStmt->setString(2, week_start);
        focusStmt->setString(3, week_start);

        std::unique_ptr<sql::ResultSet> focusRes(focusStmt->executeQuery());

        double avg_focus = 0;
        if (focusRes->next()) {
            avg_focus = focusRes->getDouble("avg_focus");
        }

        // Generate mental health summary
        std::string assessment = getMentalHealthAssessment(avg_mood, avg_energy);
        std::string summary = "Weekly Mental Health Report:\n" + assessment;

        // Find report ID
        std::unique_ptr<sql::PreparedStatement> findStmt(con->prepareStatement(
            "SELECT report_id FROM weekly_reports WHERE user_id = ? AND week_start_date = ?"
        ));
        findStmt->setInt(1, userId);
        findStmt->setString(2, week_start);

        std::unique_ptr<sql::ResultSet> findRes(findStmt->executeQuery());
        if (findRes->next()) {
            int report_id = findRes->getInt("report_id");
            // Update report with calculated averages
            report.updateReport(report_id, avg_mood, avg_energy, avg_focus, summary);

            // Show report summary
            std::cout << "\n";
            setColor(11);
            std::cout << "WEEKLY REPORT SUMMARY:\n";
            setColor(3);
            std::cout << "--------------------------------------------------------------\n";
            resetColor();
            std::cout << "Average Mood: " << avg_mood << "/10\n";
            std::cout << "Average Energy: " << avg_energy << "/10\n";
            std::cout << "Average Focus: " << avg_focus << "/10\n";
            std::cout << "Assessment: " << assessment << "\n";
        }
    }
    catch (sql::SQLException& e) {
        std::cerr << "Error updating weekly averages: " << e.what() << std::endl;
    }
}

// Simple function to view all available weekly reports
void viewWeeklyReports(Report& report, int userId) {
    clearScreen();
    printHeader("VIEW WEEKLY REPORTS");

    auto con = connectDB();
    if (!con) {
        showError("Database connection failed");
        return;
    }

    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "SELECT report_id, week_start_date, week_end_date, avg_mood_score, avg_energy_score, avg_focus_score, summary "
            "FROM weekly_reports WHERE user_id = ? ORDER BY week_start_date DESC"
        ));
        pstmt->setInt(1, userId);
        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());

        bool hasReports = false;

        while (res->next()) {
            hasReports = true;
            std::cout << " Week: " << res->getString("week_start_date")
                << " to " << res->getString("week_end_date") << "\n";
            std::cout << " Mood: " << res->getDouble("avg_mood_score") << "/10"
                << " | Energy: " << res->getDouble("avg_energy_score") << "/10"
                << " | Focus: " << res->getDouble("avg_focus_score") << "/10\n";
            std::cout << " " << res->getString("summary") << "\n\n";
        }

        if (!hasReports) {
            showInfo("No weekly reports found. Generate reports first from the main menu.");
        }
    }
    catch (sql::SQLException& e) {
        showError("Error fetching weekly reports: " + std::string(e.what()));
    }
}

// New function to view logs by date range
void viewLogsByDateRange(ActivityLog& activityLog, int userId) {
    clearScreen();
    printHeader("VIEW LOGS BY DATE RANGE");

    std::cout << "\nEnter date range (YYYY-MM-DD format):\n";
    std::string startDate = getInput("Start Date (YYYY-MM-DD): ");
    std::string endDate = getInput("End Date (YYYY-MM-DD): ");

    // Basic date validation
    if (startDate.length() != 10 || endDate.length() != 10 ||
        startDate[4] != '-' || startDate[7] != '-' ||
        endDate[4] != '-' || endDate[7] != '-') {
        showError("Invalid date format. Please use YYYY-MM-DD format.");
        return;
    }

    loadingAnimation("Fetching logs for date range");

    // View mood logs
    viewMoodEnergyLogs(activityLog, userId, false, startDate, endDate);

    // View focus logs
    viewFocusLogs(activityLog, userId, false, startDate, endDate);

    // Show statistics for the date range
    viewUserStats(activityLog, userId, true, startDate, endDate);
}

// New function to view monthly reports
void viewMonthlyReport(ActivityLog& activityLog, int userId) {
    clearScreen();
    printHeader("VIEW MONTHLY REPORT");

    std::cout << "\nEnter month and year to view report:\n";
    std::string monthStr = getInput("Month (1-12): ");
    std::string yearStr = getInput("Year (e.g., 2025): ");

    if (!isValidNumber(monthStr) || !isValidNumber(yearStr)) {
        showError("Month and year must be numbers");
        return;
    }

    int month = std::stoi(monthStr);
    int year = std::stoi(yearStr);

    if (month < 1 || month > 12) {
        showError("Month must be between 1-12");
        return;
    }

    // Create date range for the entire month
    std::string startDate = yearStr + "-" + (month < 10 ? "0" + std::to_string(month) : std::to_string(month)) + "-01";
    std::string endDate = yearStr + "-" + (month < 10 ? "0" + std::to_string(month) : std::to_string(month)) + "-31";

    loadingAnimation("Generating monthly report for " + std::to_string(month) + "/" + yearStr);

    // View logs for the month
    viewMoodEnergyLogs(activityLog, userId, false, startDate, endDate);

    // Show statistics for the month
    viewUserStats(activityLog, userId, true, startDate, endDate);
}

// Function to get date input in parts (day, month, year)
std::string getDateInput() {
    std::string day = getInput("Day (1-31): ");
    std::string month = getInput("Month (1-12): ");
    std::string year = getInput("Year (e.g., 2025): ");

    if (!isValidNumber(day) || !isValidNumber(month) || !isValidNumber(year)) {
        showError("Day, month, and year must be numbers");
        return "";
    }

    int dayNum = std::stoi(day);
    int monthNum = std::stoi(month);
    int yearNum = std::stoi(year);

    if (dayNum < 1 || dayNum > 31 || monthNum < 1 || monthNum > 12 || yearNum < 2000 || yearNum > 2100) {
        showError("Invalid date values");
        return "";
    }

    return year + "-" + (monthNum < 10 ? "0" + month : month) + "-" + (dayNum < 10 ? "0" + day : day);
}

// New function to view logs by custom date input
void viewLogsByCustomDate(ActivityLog& activityLog, int userId) {
    clearScreen();
    printHeader("VIEW LOGS BY CUSTOM DATE");

    std::cout << "\nEnter the date to view logs:\n";
    std::string date = getDateInput();

    if (date.empty()) {
        return;
    }

    loadingAnimation("Fetching logs for " + date);

    // View logs for the specific date
    viewMoodEnergyLogs(activityLog, userId, false, date, date);
    viewFocusLogs(activityLog, userId, false, date, date);
}

// Admin view weekly reports for specific student
void adminViewWeeklyReports(Report& report, User& userObj) {
    clearScreen();
    printHeader("VIEW STUDENT WEEKLY REPORTS");

    std::string userIdStr = getInput("Enter Student ID: ");
    if (!isValidNumber(userIdStr)) {
        showError("Invalid Student ID");
        return;
    }

    int userId = std::stoi(userIdStr);
    if (!userObj.userExists(userId)) {
        showError("Student ID not found");
        return;
    }

    std::string userName = userObj.getUserName(userId);
    showInfo("Viewing weekly reports for: " + userName);

    viewWeeklyReports(report, userId);
}

// Admin generate weekly report for student
void adminGenerateWeeklyReport(Report& report, ActivityLog& activityLog, User& userObj) {
    clearScreen();
    printHeader("GENERATE WEEKLY REPORT FOR STUDENT");

    std::string userIdStr = getInput("Enter Student ID: ");
    if (!isValidNumber(userIdStr)) {
        showError("Invalid Student ID");
        return;
    }

    int userId = std::stoi(userIdStr);
    if (!userObj.userExists(userId)) {
        showError("Student ID not found");
        return;
    }

    std::string userName = userObj.getUserName(userId);
    showInfo("Generating report for: " + userName);

    std::cout << "\nEnter the week start date (Monday) for the report:\n";
    std::string week_start = getInput("Week Start Date (YYYY-MM-DD): ");

    // Basic date validation
    if (week_start.length() != 10 || week_start[4] != '-' || week_start[7] != '-') {
        showError("Invalid date format. Please use YYYY-MM-DD format.");
        return;
    }

    showInfo("Generating report for week starting: " + week_start);

    loadingAnimation("Generating weekly report");
    if (report.generateWeeklyReport(userId, week_start)) {
        showSuccess("Weekly report generated successfully!");

        // Calculate and update averages
        updateWeeklyAverages(report, activityLog, userId, week_start);
    }
    else {
        showError("Failed to generate weekly report");
    }
}

// Admin view student mental health status - FIXED COLUMN ALIGNMENT
void adminViewStudentStatus(User& userObj, ActivityLog& activityLog) {
    clearScreen();
    printHeader("STUDENT MENTAL HEALTH STATUS");

    auto con = connectDB();
    if (!con) {
        showError("Database connection failed");
        return;
    }

    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "SELECT u.user_id, u.full_name, "
            "COALESCE(AVG(m.mood_score), 0) as avg_mood, "
            "COALESCE(AVG(m.energy_score), 0) as avg_energy, "
            "COUNT(m.log_id) as log_count "
            "FROM users u "
            "LEFT JOIN mood_energy_logs m ON u.user_id = m.user_id "
            "GROUP BY u.user_id, u.full_name "
            "ORDER BY avg_mood ASC, avg_energy ASC"
        ));

        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());

        std::cout << "\n";
        setColor(14);
        std::cout << "STUDENT MENTAL HEALTH STATUS:\n";
        setColor(3);
        std::cout << "================================================================================\n";
        resetColor();

        // Use setw for proper column alignment
        std::cout << std::left
            << std::setw(6) << "ID"
            << std::setw(20) << "Name"
            << std::setw(8) << "Mood"
            << std::setw(8) << "Energy"
            << std::setw(8) << "Logs"
            << "Status" << "\n";

        setColor(3);
        std::cout << "================================================================================\n";
        resetColor();

        bool hasStudents = false;
        while (res->next()) {
            hasStudents = true;
            int userId = res->getInt("user_id");
            std::string name = res->getString("full_name");
            double avgMood = res->getDouble("avg_mood");
            double avgEnergy = res->getDouble("avg_energy");
            int logCount = res->getInt("log_count");

            std::string status;
            int colorCode;

            if (logCount == 0) {
                status = "NO DATA";
                colorCode = 8; // Gray
            }
            else if (avgMood < 5.0 || avgEnergy < 5.0) {
                status = "CRITICAL";
                colorCode = 12; // Red
            }
            else if (avgMood < 7.0 || avgEnergy < 7.0) {
                status = "NEEDS ATTENTION";
                colorCode = 14; // Yellow
            }
            else {
                status = "GOOD";
                colorCode = 10; // Green
            }

            // Truncate long names
            std::string displayName = name;
            if (displayName.length() > 18) {
                displayName = displayName.substr(0, 15) + "...";
            }

            setColor(colorCode);
            std::cout << std::left
                << std::setw(6) << userId
                << std::setw(20) << displayName
                << std::setw(8) << std::fixed << std::setprecision(1) << avgMood
                << std::setw(8) << avgEnergy
                << std::setw(8) << logCount
                << status << "\n";
            resetColor();
        }

        if (!hasStudents) {
            showInfo("No students found in the system");
        }

        std::cout << "\n";
        setColor(11);
        std::cout << "LEGEND:\n";
        setColor(12); std::cout << "CRITICAL - Needs immediate intervention\n";
        setColor(14); std::cout << "NEEDS ATTENTION - Monitor regularly\n";
        setColor(10); std::cout << "GOOD - Healthy mental state\n";
        setColor(8); std::cout << "NO DATA - No mood logs recorded\n";
        resetColor();

    }
    catch (sql::SQLException& e) {
        showError("Error fetching student status: " + std::string(e.what()));
    }
}

// Admin delete user
void adminDeleteUser(Admin& admin, User& userObj) {
    clearScreen();
    printHeader("DELETE STUDENT ACCOUNT");

    std::string userIdStr = getInput("Enter Student ID to delete: ");
    if (!isValidNumber(userIdStr)) {
        showError("Invalid Student ID");
        return;
    }

    int userId = std::stoi(userIdStr);

    // Show user info first for confirmation
    std::string userInfo = userObj.getUserInfo(userId);
    if (userInfo.find("not found") != std::string::npos) {
        showError("Student ID not found");
        return;
    }

    showInfo("Student to be deleted: " + userInfo);

    std::string confirm = getInput("Are you sure you want to delete this student? (yes/no): ");
    if (confirm != "yes" && confirm != "y") {
        showInfo("Deletion cancelled");
        return;
    }

    loadingAnimation("Deleting student account and all data");
    if (admin.deleteUser(userId)) {
        showSuccess("Student account and all data deleted successfully!");
    }
    else {
        showError("Failed to delete student account");
    }
}

// Manage mood and focus for students
void manageMoodAndFocus(ActivityLog& activityLog, int userId) {
    while (true) {
        clearScreen();
        printHeader("MANAGE MOOD & FOCUS");

        std::vector<std::string> options = {
            "View My Mood/Energy Logs",
            "Log Mood/Energy",
            "View My Focus Logs",
            "Log Focus Session",
            "View Logs by Date Range",
            "View Monthly Report",
            "View Logs by Custom Date",
            "Back to Main Menu"
        };
        printMenu(options);

        setColor(15);
        std::cout << "Enter your choice: ";
        resetColor();

        std::string choiceStr;
        std::getline(std::cin, choiceStr);

        if (!isValidNumber(choiceStr)) {
            showError("Please enter a valid number");
            std::cout << "Press Enter to continue...";
            std::cin.ignore();
            continue;
        }

        int choice = std::stoi(choiceStr);

        if (choice == 1) {
            clearScreen();
            printHeader("MY MOOD/ENERGY LOGS");
            viewMoodEnergyLogs(activityLog, userId);
        }
        else if (choice == 2) {
            clearScreen();
            printHeader("LOG MOOD & ENERGY");

            std::string moodStr = getInput("Mood Score (1-10): ");
            std::string energyStr = getInput("Energy Score (1-10): ");
            std::string notes = getInput("Notes: ");

            if (!isValidNumber(moodStr) || !isValidNumber(energyStr)) {
                showError("Scores must be numbers");
            }
            else {
                int mood = std::stoi(moodStr);
                int energy = std::stoi(energyStr);

                if (mood < 1 || mood > 10 || energy < 1 || energy > 10) {
                    showError("Scores must be between 1-10");
                }
                else {
                    loadingAnimation("Logging mood and energy");
                    if (activityLog.logMoodEnergy(userId, mood, energy, notes)) {
                        showSuccess("Mood/Energy logged successfully!");
                    }
                    else {
                        showError("Failed to log mood/energy");
                    }
                }
            }
        }
        else if (choice == 3) {
            clearScreen();
            printHeader("MY FOCUS LOGS");
            viewFocusLogs(activityLog, userId);
        }
        else if (choice == 4) {
            clearScreen();
            printHeader("LOG FOCUS SESSION");

            std::string focusStr = getInput("Focus Score (1-10): ");
            std::string task = getInput("Task Description: ");
            std::string durationStr = getInput("Duration (minutes): ");

            if (!isValidNumber(focusStr) || !isValidNumber(durationStr)) {
                showError("Score and duration must be numbers");
            }
            else {
                int focus = std::stoi(focusStr);
                int duration = std::stoi(durationStr);

                if (focus < 1 || focus > 10) {
                    showError("Focus score must be between 1-10");
                }
                else if (duration <= 0) {
                    showError("Duration must be positive");
                }
                else {
                    loadingAnimation("Logging focus session");
                    if (activityLog.logFocus(userId, focus, task, duration)) {
                        showSuccess("Focus session logged successfully!");
                    }
                    else {
                        showError("Failed to log focus session");
                    }
                }
            }
        }
        else if (choice == 5) {
            viewLogsByDateRange(activityLog, userId);
        }
        else if (choice == 6) {
            viewMonthlyReport(activityLog, userId);
        }
        else if (choice == 7) {
            viewLogsByCustomDate(activityLog, userId);
        }
        else if (choice == 8) {
            break;
        }
        else {
            showError("Invalid choice");
        }

        std::cout << "Press Enter to continue...";
        std::cin.ignore();
    }
}

// Update individual user fields
void updateUserProfile(User& userObj, int userId, bool isAdmin = false) {
    while (true) {
        clearScreen();
        printHeader("UPDATE PROFILE");

        std::string currentName = userObj.getUserName(userId);
        showInfo("Current user: " + currentName);

        std::vector<std::string> options = {
            "Update Matric Number",
            "Update Email",
            "Update Password",
            "Update Full Name",
            "Back to Main Menu"
        };
        printMenu(options);

        setColor(15);
        std::cout << "Select field to update: ";
        resetColor();

        std::string choiceStr;
        std::getline(std::cin, choiceStr);

        if (!isValidNumber(choiceStr)) {
            showError("Please enter a valid number");
            std::cout << "Press Enter to continue...";
            std::cin.ignore();
            continue;
        }

        int choice = std::stoi(choiceStr);
        std::string field, value, fieldName;

        if (choice == 1) {
            field = "matric_no";
            fieldName = "Matric Number";
            value = getInput("Enter new Matric Number: ");
        }
        else if (choice == 2) {
            field = "email";
            fieldName = "Email";
            value = getInput("Enter new Email: ");
            if (!User::validateEmail(value)) {
                showError("Please enter valid email format: example@domain.com");
                continue;
            }
        }
        else if (choice == 3) {
            field = "password";
            fieldName = "Password";
            value = getHiddenInput("Enter new Password: ");
            if (!User::validatePassword(value)) {
                showError("Password must contain uppercase, lowercase, number, and symbol (min 6 characters)");
                continue;
            }
        }
        else if (choice == 4) {
            field = "full_name";
            fieldName = "Full Name";
            value = getInput("Enter new Full Name: ");
        }
        else if (choice == 5) {
            break;
        }
        else {
            showError("Invalid choice");
            continue;
        }

        if (value.empty()) {
            showError(fieldName + " cannot be empty");
            continue;
        }

        loadingAnimation("Updating " + fieldName);
        if (userObj.updateUserField(userId, field, value)) {
            showSuccess(fieldName + " updated successfully!");
        }
        else {
            showError("Failed to update " + fieldName);
        }

        std::cout << "Press Enter to continue...";
        std::cin.ignore();
    }
}

// Admin update user profile
void adminUpdateUser(User& userObj) {
    clearScreen();
    printHeader("ADMIN UPDATE USER");

    std::string userIdStr = getInput("Enter User ID to update: ");
    if (!isValidNumber(userIdStr)) {
        showError("Invalid User ID");
        return;
    }

    int userId = std::stoi(userIdStr);
    if (!userObj.userExists(userId)) {
        showError("User ID not found");
        return;
    }

    std::string userInfo = userObj.getUserInfo(userId);
    showInfo("User details: " + userInfo);

    updateUserProfile(userObj, userId, true);
}

// Admin view all users
void viewAllUsers(User& userObj) {
    const int MAX_USERS = 100;
    int userIds[MAX_USERS];
    std::string userNames[MAX_USERS];
    int userCount = 0;

    userObj.getAllUsers(userIds, userNames, userCount, MAX_USERS);

    clearScreen();
    printHeader("ALL REGISTERED STUDENTS");
    showInfo("Total Students: " + std::to_string(userCount));

    if (userCount == 0) {
        showInfo("No students found in the system");
        return;
    }

    std::cout << "\n";
    setColor(14);
    std::cout << "STUDENT LIST:\n";
    setColor(3);
    std::cout << "==============================================================\n";
    resetColor();

    for (int i = 0; i < userCount; i++) {
        std::cout << "ID: " << userIds[i] << " - " << userNames[i] << "\n";
    }
}

// Admin view user details with mental health assessment
void adminViewUserDetails(User& userObj, ActivityLog& activityLog) {
    clearScreen();
    printHeader("VIEW STUDENT DETAILS");

    std::string userIdStr = getInput("Enter Student ID: ");
    if (!isValidNumber(userIdStr)) {
        showError("Invalid Student ID");
        return;
    }

    int userId = std::stoi(userIdStr);
    if (!userObj.userExists(userId)) {
        showError("Student ID not found");
        return;
    }

    // Show user details
    std::string userDetails = userObj.getUserDetails(userId);
    std::cout << userDetails << "\n";

    // Show user statistics with assessment
    viewUserStats(activityLog, userId, true);
}

// Admin view all data
void adminViewAllData(ActivityLog& activityLog) {
    while (true) {
        clearScreen();
        printHeader("VIEW ALL DATA");

        std::vector<std::string> options = {
            "View All Mood/Energy Logs",
            "View All Focus Logs",
            "Back to Admin Menu"
        };
        printMenu(options);

        setColor(15);
        std::cout << "Enter your choice: ";
        resetColor();

        std::string choiceStr;
        std::getline(std::cin, choiceStr);

        if (choiceStr == "1") {
            clearScreen();
            printHeader("ALL MOOD/ENERGY LOGS");
            viewMoodEnergyLogs(activityLog, 0, true);
        }
        else if (choiceStr == "2") {
            clearScreen();
            printHeader("ALL FOCUS LOGS");
            viewFocusLogs(activityLog, 0, true);
        }
        else if (choiceStr == "3") {
            break;
        }
        else {
            showError("Invalid choice");
        }

        std::cout << "Press Enter to continue...";
        std::cin.ignore();
    }
}

// Main function
int main() {
    User userObj;
    ActivityLog activityLog;
    Report report;
    Admin admin;

    bool isLoggedIn = false;
    bool isAdmin = false;
    int userId = -1;

    while (true) {
        if (!isLoggedIn) {
            clearScreen();
            printHeader("NEURONOTE SYSTEM");
            showInfo("Student Mental Health Tracking System");

            std::vector<std::string> options = {
                "Student Login ",
                "Register New Student",
                "Admin Login",
                "Exit System"
            };
            printMenu(options);

            setColor(15);
            std::cout << "Enter your choice: ";
            resetColor();

            std::string choiceStr;
            std::getline(std::cin, choiceStr);

            if (choiceStr == "1") {
                clearScreen();
                printHeader("STUDENT LOGIN");

                std::string matricNo = getInput("Enter Matric Number: ");
                std::string password = getHiddenInput("Enter Password: ");

                if (matricNo.empty() || password.empty()) {
                    showError("Matric number and password are required");
                }
                else {
                    loadingAnimation("Authenticating");
                    if (userObj.login(matricNo, password, isAdmin, userId)) {
                        isLoggedIn = true;
                        std::string userName = userObj.getUserName(userId);
                        showSuccess("Login successful! Welcome " + userName + "!");
                    }
                    else {
                        showError("Login failed. Invalid matric number or password.");
                    }
                }
            }
            else if (choiceStr == "2") {
                clearScreen();
                printHeader("REGISTER NEW STUDENT");
                showInfo("Password must contain uppercase, lowercase, number, and symbol (min 6 characters)");

                std::string matric = getInput("Matric Number: ");
                std::string email = getInput("Email: ");
                std::string password = getHiddenInput("Password: ");
                std::string confirmPassword = getHiddenInput("Confirm Password: ");
                std::string fullname = getInput("Full Name: ");

                if (matric.empty() || email.empty() || password.empty() || fullname.empty()) {
                    showError("All fields are required");
                }
                else if (!User::validateEmail(email)) {
                    showError("Please enter valid email format: example@domain.com");
                }
                else if (!User::validatePassword(password)) {
                    showError("Password must contain uppercase, lowercase, number, and symbol (min 6 characters)");
                }
                else if (password != confirmPassword) {
                    showError("Passwords do not match!");
                }
                else {
                    loadingAnimation("Creating student account");
                    if (userObj.registerUser(matric, email, password, fullname, false)) {
                        showSuccess("Registration successful! You can now login.");
                    }
                    else {
                        showError("Registration failed. Matric number or email may already exist.");
                    }
                }
            }
            else if (choiceStr == "3") {
                clearScreen();
                printHeader("ADMIN LOGIN");

                std::string email = getInput("Admin Email: ");
                std::string password = getHiddenInput("Password: ");

                if (email.empty() || password.empty()) {
                    showError("Email and password are required");
                }
                else if (!User::validateEmail(email)) {
                    showError("Please enter valid email format");
                }
                else {
                    loadingAnimation("Verifying admin credentials");
                    if (admin.adminLogin(email, password)) {
                        isLoggedIn = true;
                        isAdmin = true;
                        showSuccess("Admin login successful!");
                    }
                    else {
                        showError("Admin login failed. Invalid credentials.");
                    }
                }
            }
            else if (choiceStr == "4") {
                clearScreen();
                printHeader("THANK YOU");
                showInfo("Thank you for using Neuronote System. Goodbye!");
                break;
            }
            else {
                showError("Invalid choice. Please select 1-4.");
            }

            std::cout << "Press Enter to continue...";
            std::cin.ignore();
        }
        else {
            if (isAdmin) {
                clearScreen();
                printHeader("ADMINISTRATOR PANEL");
                showInfo("Welcome Administrator");

                std::vector<std::string> options = {
                    "View All Students",
                    "View Student Details & Statistics",
                    "Update Student Profile",
                    "View Student Mental Health Status",
                    "Generate Weekly Report for Student",
                    "View Student Weekly Reports",
                    "View All Data Logs",
                    "Delete Student Account",
                    "Logout"
                };
                printMenu(options);

                setColor(15);
                std::cout << "Enter your choice: ";
                resetColor();

                std::string choiceStr;
                std::getline(std::cin, choiceStr);

                if (choiceStr == "1") {
                    viewAllUsers(userObj);
                    std::cout << "Press Enter to continue...";
                    std::cin.ignore();
                }
                else if (choiceStr == "2") {
                    adminViewUserDetails(userObj, activityLog);
                    std::cout << "Press Enter to continue...";
                    std::cin.ignore();
                }
                else if (choiceStr == "3") {
                    adminUpdateUser(userObj);
                }
                else if (choiceStr == "4") {
                    adminViewStudentStatus(userObj, activityLog);
                    std::cout << "Press Enter to continue...";
                    std::cin.ignore();
                }
                else if (choiceStr == "5") {
                    adminGenerateWeeklyReport(report, activityLog, userObj);
                    std::cout << "Press Enter to continue...";
                    std::cin.ignore();
                }
                else if (choiceStr == "6") {
                    adminViewWeeklyReports(report, userObj);
                    std::cout << "Press Enter to continue...";
                    std::cin.ignore();
                }
                else if (choiceStr == "7") {
                    adminViewAllData(activityLog);
                }
                else if (choiceStr == "8") {
                    adminDeleteUser(admin, userObj);
                    std::cout << "Press Enter to continue...";
                    std::cin.ignore();
                }
                else if (choiceStr == "9") {
                    isLoggedIn = false;
                    isAdmin = false;
                    userId = -1;
                    showSuccess("Logged out successfully");
                }
                else {
                    showError("Invalid choice");
                }
            }
            else {
                // Student menu
                clearScreen();
                printHeader("STUDENT DASHBOARD");
                std::string userName = userObj.getUserName(userId);
                showInfo("Welcome " + userName + "!");

                std::vector<std::string> options = {
                    "Manage Mood & Focus",
                    "View My Statistics",
                    "Update My Profile",
                    "Generate Weekly Report",
                    "View Weekly Reports",
                    "Logout"
                };
                printMenu(options);

                setColor(15);
                std::cout << "Enter your choice: ";
                resetColor();

                std::string choiceStr;
                std::getline(std::cin, choiceStr);

                if (choiceStr == "1") {
                    manageMoodAndFocus(activityLog, userId);
                }
                else if (choiceStr == "2") {
                    clearScreen();
                    printHeader("MY STATISTICS");
                    viewUserStats(activityLog, userId, true);
                    std::cout << "Press Enter to continue...";
                    std::cin.ignore();
                }
                else if (choiceStr == "3") {
                    updateUserProfile(userObj, userId, false);
                }
                else if (choiceStr == "4") {
                    generateWeeklyReport(report, activityLog, userId);
                    std::cout << "Press Enter to continue...";
                    std::cin.ignore();
                }
                else if (choiceStr == "5") {
                    viewWeeklyReports(report, userId);
                    std::cout << "Press Enter to continue...";
                    std::cin.ignore();
                }
                else if (choiceStr == "6") {
                    isLoggedIn = false;
                    userId = -1;
                    showSuccess("Logged out successfully");
                }
                else {
                    showError("Invalid choice");
                }
            }
        }
    }

    return 0;
}