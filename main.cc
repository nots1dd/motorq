#include "include/AlertService.hpp"
#include "include/Analytics.hpp"
#include "include/DBMan.hpp"
#include "include/TelemetryRepo.hpp"
#include "include/VehicleRepo.hpp"

#include <chrono>
#include <iostream>
#include <pqxx/pqxx>
#include <thread>

int main() {
    try {
        DbManager db("dbname=fleetdb user=fleet password=fleetpass host=localhost");

        // Ensure fleet exists
        {
            pqxx::work txn{db.conn()};
            txn.exec(
                "INSERT INTO fleets (fleet_id, name) VALUES ($1, $2) "
                "ON CONFLICT (fleet_id) DO NOTHING",
                pqxx::params{1, "Corporate"});
            txn.exec(
                "SELECT * FROM fleets"
              );
            txn.commit();
        }

        VehicleRepository vehicleRepo(db);
        TelemetryRepository telemetryRepo(db);
        AnalyticsService analytics(db);
        AlertService alerts(db);

        // --- VEHICLE 1 (normal) ---
        Vehicle v1{
            "VIN123456",
            "Tesla",
            "Model S",
            1,
            "Alice",
            RegistrationStatus::Active};

        if (!vehicleRepo.getVehicleByVin(v1.vin)) {
            vehicleRepo.createVehicle(v1);
            std::cout << "[INFO] Inserted vehicle VIN: " << v1.vin << "\n";
        } else {
            std::cout << "[INFO] Vehicle already exists: " << v1.vin << "\n";
        }

        // Telemetry for Vehicle 1
        Telemetry t1;
        t1.vin = v1.vin;
        t1.timestamp = std::chrono::system_clock::now();
        t1.latitude = 12.9716;
        t1.longitude = 77.5946;
        t1.speed = 82.3;
        t1.engineStatus = EngineStatus::On;
        t1.fuelLevel = 78.0;
        t1.odometer = 12345.67;
        t1.diagnosticCodes = {"P0420", "U0100"};
        telemetryRepo.insertTelemetry(t1);

        std::this_thread::sleep_for(std::chrono::seconds(1));
        t1.timestamp = std::chrono::system_clock::now();
        t1.speed = 79.4;
        t1.fuelLevel = 76.5;
        t1.diagnosticCodes = {};
        telemetryRepo.insertTelemetry(t1);

        Vehicle v2{
            "VIN987654",
            "Ford",
            "Mustang",
            1,
            "Bob",
            RegistrationStatus::Active};

        if (!vehicleRepo.getVehicleByVin(v2.vin)) {
            vehicleRepo.createVehicle(v2);
            std::cout << "[INFO] Inserted vehicle VIN: " << v2.vin << "\n";
        } else {
            std::cout << "[INFO] Vehicle already exists: " << v2.vin << "\n";
        }

        Telemetry t2;
        t2.vin = v2.vin;
        t2.timestamp = std::chrono::system_clock::now();
        t2.latitude = 13.0827;
        t2.longitude = 80.2707;
        t2.speed = 128.0; // Speed violation
        t2.engineStatus = EngineStatus::On;
        t2.fuelLevel = 10.5; // Low fuel
        t2.odometer = 54321.0;
        t2.diagnosticCodes = {"P0171"};
        telemetryRepo.insertTelemetry(t2);
        alerts.checkAndInsertAlertsForTelemetry(t2);

        // --- TELEMETRY REPORTS ---
        auto latest = telemetryRepo.getLatestByVin(v1.vin);
        if (latest) {
            std::cout << "[LATEST] " << latest->vin << " Speed: " << latest->speed
                      << " km/h, Fuel: " << latest->fuelLevel << "%\n";
        }

        auto history = telemetryRepo.getHistoryByVin(v1.vin, 5);
        std::cout << "[HISTORY] Found " << history.size() << " telemetry records:\n";
        for (const auto& entry : history) {
            std::cout << " - " << entry.vin << " @ " << entry.speed
                      << " km/h, Fuel: " << entry.fuelLevel << "%\n";
        }

        // --- ANALYTICS ---
        auto stats = analytics.getVehicleActivityStats();
        std::cout << "\n[ANALYTICS] Active Vehicles: " << stats.activeCount
                  << ", Inactive Vehicles: " << stats.inactiveCount << "\n";

        double avgFuel = analytics.getAverageFuelLevel();
        std::cout << "[ANALYTICS] Average Fuel Level: " << avgFuel << "%\n";

        double totalDist = analytics.getTotalDistanceLast24h();
        std::cout << "[ANALYTICS] Fleet Distance in 24h: " << totalDist << " km\n";

        // --- ALERT SUMMARY ---
        auto summary = alerts.getAlertSummary();
        std::cout << "[ALERT SUMMARY]\n";
        for (const auto& [type, severityCount] : summary) {
            for (const auto& [severity, count] : severityCount) {
                std::cout << " - " << type << " (" << severity << "): " << count << "\n";
            }
        }

        // --- VEHICLE LIST ---
        std::cout << "\n[VEHICLES]\n";
        for (const auto& veh : vehicleRepo.getAllVehicles()) {
            std::cout << veh.vin << " " << veh.manufacturer
                      << " owned by " << veh.owner << "\n";
        }

        // --- DELETE TEST DATA ---
        //vehicleRepo.deleteVehicle(v1.vin);
        //vehicleRepo.deleteVehicle(v2.vin);
        std::cout << "[INFO] Deleted vehicles VIN123456 and VIN987654\n";

    } catch (const std::exception& ex) {
        std::cerr << "Exception: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
