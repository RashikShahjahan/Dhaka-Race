-- Current development schema. accounts.py supplies the baked place registry.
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

INSERT INTO dhaka.places(kind,name)
SELECT kind,name FROM jsonb_to_recordset(:'places'::jsonb) AS p(kind text, name text);

CREATE TABLE dhaka.accounts (
    account_id uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    login text NOT NULL UNIQUE CHECK (login ~ '^[A-Za-z0-9_-]{1,48}$')
);
CREATE TABLE dhaka.characters (
    character_id uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    account_id uuid NOT NULL REFERENCES dhaka.accounts,
    world text NOT NULL REFERENCES dhaka.worlds,
    UNIQUE (account_id, world),
    UNIQUE (world, character_id),
    format integer NOT NULL DEFAULT 1 CHECK (format = 1),
    name text NOT NULL CHECK (length(name) BETWEEN 1 AND 30),
    home uuid NOT NULL REFERENCES dhaka.places,
    design integer NOT NULL DEFAULT 0 CHECK (design BETWEEN 0 AND 27),
    dye integer NOT NULL DEFAULT 0 CHECK (dye BETWEEN 0 AND 5),
    hair integer NOT NULL DEFAULT 0 CHECK (hair BETWEEN 0 AND 3),
    funds integer NOT NULL DEFAULT 2500 CHECK (funds >= 0),
    savings integer NOT NULL DEFAULT 0 CHECK (savings >= 0),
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
-- One immutable receipt per exchange. delta and item are from the first
-- character's perspective. The counterparty receives -delta and given_item.
CREATE TABLE dhaka.receipts (
    entry bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    receipt_id uuid NOT NULL UNIQUE DEFAULT gen_random_uuid(),
    world text NOT NULL,
    character_id uuid NOT NULL,
    request_id uuid NOT NULL,
    UNIQUE (character_id, request_id),
    kind text NOT NULL CHECK (kind IN ('Tong','Kitchen','Rent','Bus','Rickshaw','Deposit','Withdrawal','Trade')),
    delta integer NOT NULL,
    price integer GENERATED ALWAYS AS (abs(delta)) STORED,
    balance integer NOT NULL CHECK (balance >= 0),
    savings integer NOT NULL CHECK (savings >= 0),
    item text,
    given_item text,
    peer uuid,
    peer_balance integer CHECK (peer_balance >= 0),
    tick bigint NOT NULL CHECK (tick >= 0),
    batch integer CHECK (batch >= 0),
    tea_hour integer GENERATED ALWAYS AS
        (CASE WHEN kind='Tong' AND item='milk-tea' THEN batch END) STORED,
    FOREIGN KEY(world,character_id) REFERENCES dhaka.characters(world,character_id),
    FOREIGN KEY(world,peer) REFERENCES dhaka.characters(world,character_id),
    CHECK (peer <> character_id),
    CHECK ((kind='Trade') = (peer IS NOT NULL) AND (peer IS NULL) = (peer_balance IS NULL)),
    CHECK ((kind IN ('Tong','Kitchen')) = (batch IS NOT NULL)),
    CHECK (kind='Trade' OR (given_item IS NULL AND (item IS NOT NULL) = (batch IS NOT NULL))),
    CHECK (CASE kind WHEN 'Trade' THEN delta<>0 OR item IS NOT NULL OR given_item IS NOT NULL
                     WHEN 'Withdrawal' THEN delta>0 ELSE delta<0 END)
);
CREATE INDEX ON dhaka.receipts(character_id,entry DESC);
CREATE INDEX ON dhaka.receipts(peer,entry DESC) WHERE peer IS NOT NULL;

-- Revenue from persistent characters. Transient resident wallets stay in the simulation.
CREATE TABLE dhaka.tills (
    world text NOT NULL REFERENCES dhaka.worlds,
    merchant text NOT NULL CHECK (merchant IN ('Tong','Kitchen','Rent','Bus','Rickshaw')),
    balance bigint NOT NULL CHECK (balance >= 0),
    PRIMARY KEY(world,merchant)
);
CREATE TABLE dhaka.shop_batches (
    world text NOT NULL REFERENCES dhaka.worlds,
    merchant text NOT NULL CHECK (merchant IN ('Tong','Kitchen')),
    item text NOT NULL,
    batch integer NOT NULL CHECK (batch >= 0),
    sold integer NOT NULL CHECK (sold BETWEEN 0 AND 5),
    PRIMARY KEY(world,merchant,item,batch)
);

-- Each counter batch is identified by the absolute game hour.
CREATE TABLE dhaka.tea_batches (
    world text NOT NULL REFERENCES dhaka.worlds,
    hour integer NOT NULL CHECK (hour >= 0),
    sold integer NOT NULL CHECK (sold BETWEEN 0 AND 5),
    PRIMARY KEY (world, hour)
);

-- The address belongs to the bake. Each world has its own occupancy.
CREATE TABLE dhaka.buildings (
    building text PRIMARY KEY,
    district uuid NOT NULL REFERENCES dhaka.places
);
INSERT INTO dhaka.buildings SELECT 'road5',place_id FROM dhaka.places
    WHERE kind='district' AND name='Banasree';
CREATE TABLE dhaka.units (
    unit integer PRIMARY KEY,
    building text NOT NULL REFERENCES dhaka.buildings,
    door text NOT NULL,
    UNIQUE(building,door)
);
INSERT INTO dhaka.units VALUES (1,'road5','1A'), (2,'road5','1B'), (3,'road5','1C');

CREATE TABLE dhaka.leases (
    world text NOT NULL,
    unit integer NOT NULL REFERENCES dhaka.units,
    owner uuid NOT NULL,
    start_minute integer NOT NULL CHECK (start_minute >= 0),
    daily integer NOT NULL CHECK (daily > 0),
    PRIMARY KEY(world,unit),
    UNIQUE(world,owner),
    FOREIGN KEY(world,owner) REFERENCES dhaka.characters(world,character_id)
);
CREATE TABLE dhaka.rent_payments (
    receipt_id uuid NOT NULL UNIQUE REFERENCES dhaka.receipts(receipt_id),
    world text NOT NULL,
    unit integer NOT NULL,
    through_day integer NOT NULL CHECK (through_day > 0),
    paid integer NOT NULL CHECK (paid > 0),
    tick bigint NOT NULL CHECK (tick >= 0),
    PRIMARY KEY(world,unit,through_day),
    FOREIGN KEY(world,unit) REFERENCES dhaka.leases
);
CREATE TABLE dhaka.guest_keys (
    key_id integer GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    world text NOT NULL,
    unit integer NOT NULL,
    guest uuid NOT NULL,
    decorate boolean NOT NULL,
    UNIQUE(world,unit,guest),
    FOREIGN KEY(world,unit) REFERENCES dhaka.leases,
    FOREIGN KEY(world,guest) REFERENCES dhaka.characters(world,character_id)
);
CREATE TABLE dhaka.furnishings (
    world text NOT NULL,
    unit integer NOT NULL,
    palette integer NOT NULL DEFAULT 0 CHECK (palette BETWEEN 0 AND 2),
    rug boolean NOT NULL DEFAULT false,
    PRIMARY KEY(world,unit),
    FOREIGN KEY(world,unit) REFERENCES dhaka.leases
);
CREATE TABLE dhaka.pantry (
    world text NOT NULL,
    unit integer NOT NULL,
    slot integer NOT NULL CHECK (slot BETWEEN 0 AND 11),
    item text NOT NULL,
    PRIMARY KEY(world,unit,slot),
    FOREIGN KEY(world,unit) REFERENCES dhaka.leases
);

-- One fleet per world. Stops 1 and 2 are Road 5 and Hatirjheel.
-- The bus has a permanent home terminal and runs from the city clock.
CREATE TABLE dhaka.vehicles (
    world text NOT NULL REFERENCES dhaka.worlds,
    vehicle smallint NOT NULL CHECK (vehicle BETWEEN 1 AND 3),
    owner uuid,
    bay smallint NOT NULL DEFAULT 1 CHECK (bay IN (1,2)),
    PRIMARY KEY (world,vehicle),
    FOREIGN KEY (world,owner) REFERENCES dhaka.characters(world,character_id),
    CHECK (vehicle=1 OR owner IS NULL),
    CHECK (vehicle<>3 OR bay=1)
);
CREATE TABLE dhaka.fares (
    receipt_id uuid NOT NULL UNIQUE REFERENCES dhaka.receipts(receipt_id),
    world text NOT NULL,
    character_id uuid NOT NULL,
    request_id uuid NOT NULL,
    vehicle smallint NOT NULL CHECK (vehicle IN (2,3)),
    origin smallint NOT NULL CHECK (origin IN (1,2)),
    price integer NOT NULL CHECK (price>0),
    balance integer NOT NULL CHECK (balance>=0),
    tick bigint NOT NULL CHECK (tick>=0),
    PRIMARY KEY (character_id,request_id),
    FOREIGN KEY (world,vehicle) REFERENCES dhaka.vehicles(world,vehicle),
    FOREIGN KEY (world,character_id) REFERENCES dhaka.characters(world,character_id)
);
