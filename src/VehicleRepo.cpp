#include "../include/VehicleRepo.hpp"
#include <pqxx/pqxx>

VehicleRepository::VehicleRepository(DbManager &db) : db(db) {}

void VehicleRepository::createVehicle(const Vehicle &v) {
  pqxx::work txn{db.conn()};
  txn.exec("INSERT INTO vehicles (vin, manufacturer, model, fleet_id, "
           "owner, registration_status) VALUES ($1, $2, $3, $4, $5, $6)",
           pqxx::params{v.vin, v.manufacturer, v.model, v.fleetId, v.owner,
                        statusToString(v.status)});
  txn.commit();
}

std::vector<Vehicle> VehicleRepository::getAllVehicles() {
  pqxx::work txn{db.conn()};
  pqxx::result res = txn.exec("SELECT vin, manufacturer, model, fleet_id, "
                              "owner, registration_status FROM vehicles");

  std::vector<Vehicle> vehicles;
  for (const auto &row : res) {
    vehicles.push_back(Vehicle{
        row["vin"].c_str(), row["manufacturer"].c_str(), row["model"].c_str(),
        row["fleet_id"].as<int>(), row["owner"].c_str(),
        stringToStatus(row["registration_status"].c_str())});
  }
  return vehicles;
}

std::optional<Vehicle>
VehicleRepository::getVehicleByVin(const std::string &vin) {
  pqxx::work txn{db.conn()};
  pqxx::result res =
      txn.exec("SELECT vin, manufacturer, model, fleet_id, owner, "
               "registration_status FROM vehicles WHERE vin = $1",
               pqxx::params{vin});

  if (res.empty())
    return std::nullopt;

  auto row = res[0];
  return Vehicle{
      row["vin"].c_str(),   row["manufacturer"].c_str(),
      row["model"].c_str(), row["fleet_id"].as<int>(),
      row["owner"].c_str(), stringToStatus(row["registration_status"].c_str())};
}

void VehicleRepository::deleteVehicle(const std::string &vin) {
  pqxx::work txn{db.conn()};
  txn.exec("DELETE FROM vehicles WHERE vin = $1", pqxx::params{vin});
  txn.commit();
}
