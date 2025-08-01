#include "../include/AlertService.hpp"
#include <iostream>
#include <pqxx/pqxx>

AlertService::AlertService(DbManager &db) : db(db) {}

AlertSummary AlertService::getAlertSummary() {
  pqxx::work txn{db.conn()};
  AlertSummary summary;

  auto res = txn.exec(R"(
    SELECT alert_type, severity, COUNT(*) 
    FROM alerts 
    GROUP BY alert_type, severity
  )");

  for (const auto &row : res) {
    std::string type = row[0].as<std::string>();
    std::string severity = row[1].as<std::string>();
    int count = row[2].as<int>();
    summary[type][severity] = count;
  }

  txn.commit();
  return summary;
}

void AlertService::checkAndInsertAlertsForTelemetry(const Telemetry &t) {
  constexpr double SPEED_LIMIT = 120.0;
  constexpr int PENALTY_INCREMENT = 3;
  constexpr int PENALTY_DECREMENT = 1;
  constexpr int PENALTY_THRESHOLD = 5;

  pqxx::work txn{db.conn()};

  // Fetch existing penalty
  int currentPenalty = 0;
  bool hasRow = false;
  try {
    auto res = txn.exec("SELECT penalty FROM speeding_penalties WHERE vin = $1",
                        pqxx::params{t.vin});

    if (!res.empty()) {
      currentPenalty = res[0][0].as<int>();
      hasRow = true;
    }
  } catch (...) {
    // Default to 0 on any failure
  }

  // Update penalty based on speed
  if (t.speed > SPEED_LIMIT) {
    std::cout << "-> Added penalty!" << std::endl;
    currentPenalty += PENALTY_INCREMENT;
  } else if (currentPenalty > 0) {
    currentPenalty = std::max(0, currentPenalty - PENALTY_DECREMENT);
  }

  // Upsert penalty
  if (hasRow) {
    txn.exec("UPDATE speeding_penalties SET penalty = $1, last_updated "
             "= NOW() WHERE vin = $2",
             pqxx::params{currentPenalty, t.vin});
  } else {
    txn.exec("INSERT INTO speeding_penalties (vin, penalty) VALUES ($1, $2)",
             pqxx::params{t.vin, currentPenalty});
  }

  // Smart alert management
  if (currentPenalty >= PENALTY_THRESHOLD) {
    // Insert only if no active alert
    auto existing = txn.exec(
        R"(SELECT 1 FROM alerts WHERE vin = $1 AND alert_type = 'Speeding')",
        pqxx::params{t.vin});

    if (existing.empty()) {
      txn.exec(
          R"(
            INSERT INTO alerts (vin, alert_type, severity, message, timestamp)
            VALUES ($1, 'Speeding', 'High', $2, NOW())
          )",
          pqxx::params{t.vin, "Smart alert: sustained high speed (" +
                                  std::to_string(t.speed) + " km/h)"});
    }
  } else {
    // Remove alert if penalty = 0
    txn.exec("DELETE FROM alerts WHERE vin = $1 AND alert_type = 'Speeding'",
             pqxx::params{t.vin});
  }

  // LOW FUEL ALERT (unchanged)
  if (t.fuelLevel < 15.0) {
    std::string severity = t.fuelLevel < 5.0 ? "High" : "Medium";
    txn.exec(
        R"(
          INSERT INTO alerts (vin, alert_type, severity, message, timestamp)
          VALUES ($1, 'LowFuel', $2, $3, NOW())
        )",
        pqxx::params{t.vin, severity,
                     "Fuel critically low: " + std::to_string(t.fuelLevel) +
                         "%"});
  }

  txn.commit();
}
