#ifndef REPORT_H
#define REPORT_H

#include "Database.h"
#include <string>
#include <memory>

class Report {
private:
    std::shared_ptr<sql::Connection> con;

public:
    Report();
    bool generateWeeklyReport(int user_id, const std::string& week_start_date);
    std::string viewReport(int user_id, const std::string& week_start_date);
    bool updateReport(int report_id, double avg_mood_score, double avg_energy_score, double avg_focus_score, const std::string& summary);
    bool deleteReport(int report_id);
};

#endif