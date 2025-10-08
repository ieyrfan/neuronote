#ifndef ACTIVITYLOG_H
#define ACTIVITYLOG_H

#include "Database.h"
#include <string>
#include <memory>

class ActivityLog {
private:
    std::shared_ptr<sql::Connection> con;

public:
    ActivityLog();
    bool logMoodEnergy(int user_id, int mood_score, int energy_score, const std::string& notes);
    bool updateMoodEnergy(int log_id, int mood_score, int energy_score, const std::string& notes);
    bool deleteMoodEnergy(int log_id);
    bool logFocus(int user_id, int focus_score, const std::string& task_description, int duration_minutes);
    bool updateFocus(int focus_id, int focus_score, const std::string& task_description, int duration_minutes);
    bool deleteFocus(int focus_id);
};

#endif