#ifndef DATABASE_H
#define DATABASE_H

#include <mysql_connection.h>
#include <cppconn/driver.h>
#include <cppconn/exception.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <iostream>
#include <memory>

const std::string server = "tcp://127.0.0.1:3306";
const std::string username = "root";
const std::string password = "";
const std::string database = "neuronote_db";

inline std::shared_ptr<sql::Connection> connectDB() {
    try {
        sql::Driver* driver = get_driver_instance();
        std::shared_ptr<sql::Connection> con(driver->connect(server, username, password));
        con->setSchema(database);
        return con;
    }
    catch (sql::SQLException& e) {
        std::cerr << "Database connection error: " << e.what() << std::endl;
        return nullptr;
    }
}

#endif