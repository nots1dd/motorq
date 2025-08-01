CREATE TABLE IF NOT EXISTS fleets (
    fleet_id SERIAL PRIMARY KEY,
    name TEXT NOT NULL UNIQUE
);

CREATE TABLE IF NOT EXISTS vehicles (
    vin TEXT PRIMARY KEY,
    manufacturer TEXT NOT NULL,
    model TEXT NOT NULL,
    fleet_id INTEGER REFERENCES fleets(fleet_id) ON DELETE SET NULL,
    owner TEXT,
    registration_status TEXT NOT NULL CHECK (
        registration_status IN ('Active', 'Maintenance', 'Decommissioned')
    )
);

CREATE TABLE IF NOT EXISTS telemetry (
    id BIGSERIAL PRIMARY KEY,
    vin TEXT NOT NULL,
    timestamp TIMESTAMP NOT NULL DEFAULT NOW(),
    latitude DOUBLE PRECISION NOT NULL,
    longitude DOUBLE PRECISION NOT NULL,
    speed DOUBLE PRECISION NOT NULL,
    engine_status TEXT NOT NULL CHECK (
        engine_status IN ('On', 'Off', 'Idle')
    ),
    fuel_level DOUBLE PRECISION NOT NULL,
    odometer DOUBLE PRECISION NOT NULL,
    diagnostic_codes TEXT[] DEFAULT '{}'
);
