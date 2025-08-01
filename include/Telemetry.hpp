#pragma once
#include <chrono>
#include <string>
#include <vector>

enum class EngineStatus { On, Off, Idle };

struct Telemetry {
  std::string vin;
  std::chrono::system_clock::time_point timestamp;
  double latitude;
  double longitude;
  double speed;
  EngineStatus engineStatus;
  double fuelLevel;
  double odometer;
  std::vector<std::string> diagnosticCodes;
};

inline EngineStatus engineStatusFromString(const std::string &status) {
  if (status == "On")
    return EngineStatus::On;
  if (status == "Off")
    return EngineStatus::Off;
  if (status == "Idle")
    return EngineStatus::Idle;
  throw std::invalid_argument("Unknown engine status: " + status);
}

inline std::string engineStatusToString(EngineStatus s) {
  switch (s) {
  case EngineStatus::On:
    return "On";
  case EngineStatus::Off:
    return "Off";
  case EngineStatus::Idle:
    return "Idle";
  }
  return "Unknown";
}

inline EngineStatus stringToEngineStatus(const std::string &s) {
  if (s == "On")
    return EngineStatus::On;
  if (s == "Off")
    return EngineStatus::Off;
  if (s == "Idle")
    return EngineStatus::Idle;
  throw std::runtime_error("Invalid engine status: " + s);
}
