-- Add to an existing M3 database once, while the server is stopped.
-- The world has one Road 5 milk-tea counter. An absolute hour identifies
-- each fresh batch even at midnight. Old M3 receipts predate the counter.
CREATE TABLE dhaka.tea_batches (
    world text NOT NULL REFERENCES dhaka.worlds,
    hour integer NOT NULL CHECK (hour >= 0),
    sold integer NOT NULL CHECK (sold BETWEEN 0 AND 5),
    PRIMARY KEY (world, hour)
);
ALTER TABLE dhaka.receipts ADD COLUMN tea_hour integer;
