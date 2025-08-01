#pragma once
#include <stdexcept>
#include <string>

enum class RegistrationStatus { Active, Maintenance, Decommissioned };

struct Vehicle {
  std::string vin;
  std::string manufacturer;
  std::string model;
  int fleetId;
  std::string owner;
  RegistrationStatus status;
};

inline std::string statusToString(RegistrationStatus status) {
  switch (status) {
  case RegistrationStatus::Active:
    return "Active";
  case RegistrationStatus::Maintenance:
    return "Maintenance";
  case RegistrationStatus::Decommissioned:
    return "Decommissioned";
  }
  return "Unknown";
}

inline RegistrationStatus stringToStatus(const std::string &str) {
  if (str == "Active")
    return RegistrationStatus::Active;
  if (str == "Maintenance")
    return RegistrationStatus::Maintenance;
  if (str == "Decommissioned")
    return RegistrationStatus::Decommissioned;
  throw std::runtime_error("Invalid registration status: " + str);
}
