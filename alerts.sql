-- ENUMs
CREATE TYPE alert_type_enum AS ENUM ('LowFuel', 'Speeding');
CREATE TYPE severity_enum AS ENUM ('Low', 'Medium', 'High');

-- Tables
CREATE TABLE IF NOT EXISTS speeding_penalties (
  vin TEXT PRIMARY KEY,
  penalty INTEGER NOT NULL DEFAULT 0,
  last_updated TIMESTAMPTZ DEFAULT NOW()
);

CREATE TABLE IF NOT EXISTS alerts (
  id SERIAL PRIMARY KEY,
  vin TEXT NOT NULL,
  alert_type alert_type_enum NOT NULL,
  severity severity_enum NOT NULL,
  message TEXT,
  timestamp TIMESTAMPTZ DEFAULT NOW()
);
