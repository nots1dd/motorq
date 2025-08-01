#pragma once
#include "DBMan.hpp"
#include "Vehicle.hpp"
#include <optional>
#include <vector>

class VehicleRepository {
public:
  VehicleRepository(DbManager &db);

  void createVehicle(const Vehicle &v);
  std::vector<Vehicle> getAllVehicles();
  std::optional<Vehicle> getVehicleByVin(const std::string &vin);
  void deleteVehicle(const std::string &vin);

private:
  DbManager &db;
};
