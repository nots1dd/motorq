#include "../include/TelemetryRepo.hpp"
#include "../include/Telemetry.hpp"
#include <iomanip>
#include <pqxx/pqxx>
#include <sstream>

auto to_iso_string(std::chrono::system_clock::time_point tp) -> std::string {
  std::time_t tt = std::chrono::system_clock::to_time_t(tp);
  std::tm tm = *std::gmtime(&tt);

  std::ostringstream oss;
  oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
  return oss.str();
}

TelemetryRepository::TelemetryRepository(DbManager &db) : db(db) {}

void TelemetryRepository::insertTelemetry(const Telemetry &t) {
  pqxx::work txn{db.conn()};

  std::stringstream diagStream;
  diagStream << '{';
  for (size_t i = 0; i < t.diagnosticCodes.size(); ++i) {
    diagStream << '"' << t.diagnosticCodes[i] << '"';
    if (i + 1 < t.diagnosticCodes.size())
      diagStream << ',';
  }
  diagStream << '}';

  txn.exec(
      "INSERT INTO telemetry (vin, latitude, longitude, speed, engine_status, "
      "fuel_level, odometer, diagnostic_codes, timestamp) "
      "VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9)",
      pqxx::params{t.vin, t.latitude, t.longitude, t.speed,
                   engineStatusToString(t.engineStatus), t.fuelLevel,
                   t.odometer, diagStream.str(), to_iso_string(t.timestamp)});

  txn.commit();
}

std::optional<Telemetry>
TelemetryRepository::getLatestByVin(const std::string &vin) {
  pqxx::work txn{db.conn()};
  auto res = txn.exec(
      "SELECT * FROM telemetry WHERE vin = $1 ORDER BY timestamp DESC LIMIT 1",
      pqxx::params{vin});
  txn.commit();

  if (res.empty())
    return std::nullopt;

  const auto &row = res[0];
  Telemetry t;
  t.vin = row["vin"].c_str();
  t.latitude = row["latitude"].as<double>();
  t.longitude = row["longitude"].as<double>();
  t.speed = row["speed"].as<double>();
  t.engineStatus = engineStatusFromString(row["engine_status"].c_str());
  t.fuelLevel = row["fuel_level"].as<double>();
  t.odometer = row["odometer"].as<double>();

  // Timestamp parsing
  {
    std::istringstream tsstream(row["timestamp"].c_str());
    std::tm tmb = {};
    tsstream >> std::get_time(&tmb, "%Y-%m-%d %H:%M:%S");
    t.timestamp = std::chrono::system_clock::from_time_t(std::mktime(&tmb));
  }

  // Diagnostic codes parsing
  {
    pqxx::array_parser parser{row["diagnostic_codes"].c_str()};
    std::pair<pqxx::array_parser::juncture, std::string> tok;
    while ((tok = parser.get_next()).first !=
           pqxx::array_parser::juncture::done) {
      if (tok.first == pqxx::array_parser::juncture::string_value)
        t.diagnosticCodes.emplace_back(tok.second);
    }
  }

  return t;
}

std::vector<Telemetry>
TelemetryRepository::getHistoryByVin(const std::string &vin, int limit) {
  pqxx::work txn{db.conn()};
  auto res = txn.exec(
      "SELECT * FROM telemetry WHERE vin = $1 ORDER BY timestamp DESC LIMIT $2",
      pqxx::params{vin, limit});
  txn.commit();

  std::vector<Telemetry> history;
  for (const auto &row : res) {
    Telemetry t;
    t.vin = row["vin"].c_str();
    t.latitude = row["latitude"].as<double>();
    t.longitude = row["longitude"].as<double>();
    t.speed = row["speed"].as<double>();
    t.engineStatus = engineStatusFromString(row["engine_status"].c_str());
    t.fuelLevel = row["fuel_level"].as<double>();
    t.odometer = row["odometer"].as<double>();

    // Timestamp parsing
    {
      std::istringstream tsstream(row["timestamp"].c_str());
      std::tm tmb = {};
      tsstream >> std::get_time(&tmb, "%Y-%m-%d %H:%M:%S");
      t.timestamp = std::chrono::system_clock::from_time_t(std::mktime(&tmb));
    }

    // Diagnostic codes parsing
    {
      pqxx::array_parser parser{row["diagnostic_codes"].c_str()};
      std::pair<pqxx::array_parser::juncture, std::string> tok;
      while ((tok = parser.get_next()).first !=
             pqxx::array_parser::juncture::done) {
        if (tok.first == pqxx::array_parser::juncture::string_value)
          t.diagnosticCodes.emplace_back(tok.second);
      }
    }

    history.push_back(std::move(t));
  }

  return history;
}
