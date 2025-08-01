#include "../include/DBMan.hpp"

DbManager::DbManager(const std::string &connectionStr) {
  connection = std::make_unique<pqxx::connection>(connectionStr);
  if (!connection->is_open()) {
    throw std::runtime_error("Failed to open DB connection");
  }
}

pqxx::connection &DbManager::conn() { return *connection; }
