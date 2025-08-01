#include "../include/Analytics.hpp"
#include <pqxx/pqxx>

AnalyticsService::AnalyticsService(DbManager &db) : db(db) {}

FleetAnalytics AnalyticsService::getVehicleActivityStats() {
  pqxx::work txn{db.conn()};

  auto activeRes = txn.exec(R"(
    SELECT COUNT(DISTINCT vin)
    FROM telemetry
    WHERE timestamp >= NOW() - INTERVAL '24 hours'
  )");

  auto totalRes = txn.exec("SELECT COUNT(*) FROM vehicles");

  FleetAnalytics stats;
  stats.activeCount = activeRes[0][0].as<int>();
  stats.inactiveCount = totalRes[0][0].as<int>() - stats.activeCount;

  txn.commit();
  return stats;
}

double AnalyticsService::getAverageFuelLevel() {
  pqxx::work txn{db.conn()};
  auto res = txn.exec(R"(
    SELECT AVG(sub.fuel_level)
    FROM (
      SELECT DISTINCT ON (vin) vin, fuel_level
      FROM telemetry
      ORDER BY vin, timestamp DESC
    ) AS sub
  )");
  txn.commit();

  return res[0][0].is_null() ? 0.0 : res[0][0].as<double>();
}

double AnalyticsService::getTotalDistanceLast24h() {
  pqxx::work txn{db.conn()};
  auto res = txn.exec(R"(
    SELECT SUM(latest.odometer - earliest.odometer)
    FROM (
      SELECT vin,
             MAX(odometer) AS odometer
      FROM telemetry
      WHERE timestamp >= NOW() - INTERVAL '24 hours'
      GROUP BY vin
    ) AS latest
    JOIN (
      SELECT vin,
             MIN(odometer) AS odometer
      FROM telemetry
      WHERE timestamp >= NOW() - INTERVAL '24 hours'
      GROUP BY vin
    ) AS earliest
    ON latest.vin = earliest.vin
  )");
  txn.commit();

  return res[0][0].is_null() ? 0.0 : res[0][0].as<double>();
}
