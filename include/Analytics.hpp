#pragma once
#include "DBMan.hpp"

struct FleetAnalytics {
  int activeCount;
  int inactiveCount;
};

class AnalyticsService {
public:
  AnalyticsService(DbManager &db);

  FleetAnalytics getVehicleActivityStats();
  double getAverageFuelLevel();
  double getTotalDistanceLast24h();

private:
  DbManager &db;
};
