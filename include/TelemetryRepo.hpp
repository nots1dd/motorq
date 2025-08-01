#pragma once
#include "DBMan.hpp"
#include "Telemetry.hpp"
#include <optional>

class TelemetryRepository {
public:
  TelemetryRepository(DbManager &db);

  void insertTelemetry(const Telemetry &t);
  std::optional<Telemetry> getLatestByVin(const std::string &vin);
  std::vector<Telemetry> getHistoryByVin(const std::string &vin,
                                         int limit = 100);

private:
  DbManager &db;
};
