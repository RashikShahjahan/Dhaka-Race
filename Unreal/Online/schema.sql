-- Run once in a dedicated database. A different format needs an explicit migration.
CREATE SCHEMA dhaka;
CREATE TABLE dhaka.worlds (
    world text PRIMARY KEY CHECK (world ~ '^[A-Za-z0-9_-]{1,48}$'),
    format integer NOT NULL DEFAULT 1 CHECK (format = 1),
    tick bigint NOT NULL DEFAULT 0 CHECK (tick >= 0),
    saved_at timestamptz NOT NULL DEFAULT clock_timestamp()
);

-- Keep these keys through rebakes. A rename changes the lookup, never the key.
CREATE TABLE dhaka.places (
    place_id uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    kind text NOT NULL,
    name text NOT NULL,
    UNIQUE (kind, name)
);

CREATE TABLE dhaka.accounts (
    account_id uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    login text NOT NULL UNIQUE CHECK (login ~ '^[A-Za-z0-9_-]{1,48}$')
);
CREATE TABLE dhaka.characters (
    character_id uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    account_id uuid NOT NULL REFERENCES dhaka.accounts,
    world text NOT NULL REFERENCES dhaka.worlds,
    UNIQUE (account_id, world),
    format integer NOT NULL DEFAULT 1 CHECK (format = 1),
    name text NOT NULL CHECK (length(name) BETWEEN 1 AND 30),
    home uuid NOT NULL REFERENCES dhaka.places,
    design integer NOT NULL DEFAULT 0 CHECK (design BETWEEN 0 AND 27),
    dye integer NOT NULL DEFAULT 0 CHECK (dye BETWEEN 0 AND 5),
    hair integer NOT NULL DEFAULT 0 CHECK (hair BETWEEN 0 AND 3),
    funds integer NOT NULL DEFAULT 2500 CHECK (funds >= 0),
    overdue integer NOT NULL DEFAULT 0 CHECK (overdue >= 0),
    food real NOT NULL DEFAULT 62 CHECK (food BETWEEN 0 AND 100),
    energy real NOT NULL DEFAULT 81 CHECK (energy BETWEEN 0 AND 100),
    clean real NOT NULL DEFAULT 68 CHECK (clean BETWEEN 0 AND 100),
    social real NOT NULL DEFAULT 53 CHECK (social BETWEEN 0 AND 100),
    joy real NOT NULL DEFAULT 74 CHECK (joy BETWEEN 0 AND 100)
);
CREATE TABLE dhaka.tickets (
    digest bytea PRIMARY KEY CHECK (octet_length(digest) = 32),
    character_id uuid NOT NULL REFERENCES dhaka.characters,
    expires timestamptz NOT NULL DEFAULT clock_timestamp() + interval '2 minutes'
);
CREATE TABLE dhaka.inventory (
    character_id uuid NOT NULL REFERENCES dhaka.characters,
    slot integer NOT NULL CHECK (slot BETWEEN 0 AND 5),
    item text NOT NULL,
    PRIMARY KEY (character_id, slot)
);
CREATE TABLE dhaka.receipts (
    receipt_id uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    character_id uuid NOT NULL REFERENCES dhaka.characters,
    request_id uuid NOT NULL,
    UNIQUE (character_id, request_id),
    item text NOT NULL,
    price integer NOT NULL CHECK (price > 0),
    balance integer NOT NULL CHECK (balance >= 0),
    tick bigint NOT NULL CHECK (tick >= 0)
);
