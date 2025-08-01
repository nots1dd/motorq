#pragma once
#include "DBMan.hpp"
#include "Telemetry.hpp"

#include <map>

enum class AlertType { SpeedViolation, LowFuel };
enum class Severity { Low, Medium, High };

inline std::string to_string(AlertType type) {
  switch (type) {
  case AlertType::SpeedViolation:
    return "SpeedViolation";
  case AlertType::LowFuel:
    return "LowFuel";
  }
  return "Unknown";
}

inline std::string to_string(Severity level) {
  switch (level) {
  case Severity::Low:
    return "Low";
  case Severity::Medium:
    return "Medium";
  case Severity::High:
    return "High";
  }
  return "Unknown";
}

using AlertSummary = std::map<std::string, std::map<std::string, int>>;

class AlertService {
public:
  AlertService(DbManager &db);
  void checkAndInsertAlertsForTelemetry(const Telemetry &t);
  AlertSummary getAlertSummary();

private:
  DbManager &db;
};
