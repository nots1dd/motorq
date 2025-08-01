#pragma once
#include <memory>
#include <pqxx/pqxx>

class DbManager {
public:
  DbManager(const std::string &connectionStr);

  pqxx::connection &conn();

private:
  std::unique_ptr<pqxx::connection> connection;
};
