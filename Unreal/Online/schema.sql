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

-- M14. Unconfigured development worlds retain M3 test tickets. Once a
-- release is staged, even valid tickets require admission to that world.
CREATE TABLE dhaka.releases (
    world text PRIMARY KEY REFERENCES dhaka.worlds,
    mode text NOT NULL CHECK (mode IN ('maintenance','invited','public')),
    capacity integer NOT NULL CHECK (capacity BETWEEN 1 AND 32),
    notice text NOT NULL CHECK (length(notice) <= 160),
    support text NOT NULL CHECK (length(support) BETWEEN 1 AND 80)
);
CREATE TABLE dhaka.invitations (
    world text NOT NULL REFERENCES dhaka.releases,
    character_id uuid PRIMARY KEY,
    FOREIGN KEY(world,character_id) REFERENCES dhaka.characters(world,character_id)
);
ALTER TABLE dhaka.characters ADD COLUMN generation bigint NOT NULL DEFAULT 0;
CREATE TABLE dhaka.recoveries (
    character_id uuid NOT NULL REFERENCES dhaka.characters,
    generation bigint NOT NULL,
    operator_name text NOT NULL,
    reason text NOT NULL CHECK (length(reason) BETWEEN 1 AND 200),
    recovered_at timestamptz NOT NULL DEFAULT clock_timestamp(),
    PRIMARY KEY(character_id,generation)
);

-- M9. One leased counter beside the public Road 5 tong per world.
CREATE TABLE dhaka.stalls (
    world text PRIMARY KEY REFERENCES dhaka.worlds,
    owner uuid NOT NULL,
    through_day integer NOT NULL CHECK (through_day>=0),
    cash integer NOT NULL DEFAULT 0 CHECK (cash>=0),
    stock integer NOT NULL DEFAULT 0 CHECK (stock BETWEEN 0 AND 32),
    price integer NOT NULL DEFAULT 20 CHECK (price BETWEEN 10 AND 40),
    delivery integer,
    invitee uuid,
    expiry integer,
    FOREIGN KEY(world,owner) REFERENCES dhaka.characters(world,character_id),
    FOREIGN KEY(world,invitee) REFERENCES dhaka.characters(world,character_id),
    CHECK ((invitee IS NULL) = (expiry IS NULL) AND invitee<>owner)
);
CREATE TABLE dhaka.stall_shifts (
    shift bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    world text NOT NULL REFERENCES dhaka.stalls,
    employee uuid,
    resident integer,
    name text NOT NULL,
    started integer NOT NULL,
    until_minute integer NOT NULL CHECK (until_minute>started),
    attended integer NOT NULL DEFAULT 0 CHECK (attended BETWEEN 0 AND until_minute-started),
    ended integer CHECK (ended>=started),
    UNIQUE(world,shift),
    FOREIGN KEY(world,employee) REFERENCES dhaka.characters(world,character_id),
    CHECK ((employee IS NULL) <> (resident IS NULL))
);
CREATE UNIQUE INDEX stall_on_duty ON dhaka.stall_shifts(world) WHERE ended IS NULL;
-- delta and cups are changes to the stall. wallet belongs to character_id.
-- A resident's wallet moves by -delta on sales and wages.
CREATE TABLE dhaka.stall_entries (
    entry bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    world text NOT NULL REFERENCES dhaka.stalls,
    minute integer NOT NULL CHECK (minute>=0),
    kind text NOT NULL CHECK (kind IN ('Capital','Lease','Pack','Order','Flood','Delivery',
                                      'Sale','Crowd','Takeaway','Wages')),
    delta integer NOT NULL,
    cups integer NOT NULL,
    character_id uuid,
    wallet integer NOT NULL,
    resident integer,
    name text NOT NULL,
    shift bigint,
    FOREIGN KEY(world,shift) REFERENCES dhaka.stall_shifts(world,shift),
    FOREIGN KEY(world,character_id) REFERENCES dhaka.characters(world,character_id),
    CHECK (character_id IS NULL OR (resident IS NULL AND wallet=-delta)),
    CHECK (character_id IS NOT NULL OR wallet=0),
    CHECK (kind<>'Wages' OR shift IS NOT NULL)
);
CREATE INDEX ON dhaka.stall_entries(world,minute);
CREATE UNIQUE INDEX stall_pay_once ON dhaka.stall_entries(shift) WHERE kind='Wages';
CREATE UNIQUE INDEX stall_round_once ON dhaka.stall_entries(world,minute,kind) WHERE kind IN ('Sale','Crowd');
CREATE UNIQUE INDEX stall_buyer_once ON dhaka.stall_entries(world,(minute/1440),resident)
    WHERE kind IN ('Sale','Crowd');

-- M11. One invitation becomes the fixture and its single final result.
CREATE TABLE dhaka.events (
    world text NOT NULL,
    event_id bigint GENERATED ALWAYS AS IDENTITY,
    host uuid NOT NULL,
    guest uuid NOT NULL CHECK (guest<>host),
    kind text NOT NULL CHECK (kind IN ('cricket','cup','carrom','badminton','dinner','festival')),
    venue text NOT NULL,
    starts integer NOT NULL CHECK (starts>=0),
    ends integer NOT NULL CHECK (ends>starts),
    host_arrived integer CHECK (host_arrived>=starts AND host_arrived<ends),
    guest_arrived integer CHECK (guest_arrived>=starts AND guest_arrived<ends),
    state text NOT NULL DEFAULT 'invited'
        CHECK (state IN ('invited','planned','live','withdrawn','expired','met','score','forfeit','abandoned','timeout')),
    home_points integer NOT NULL DEFAULT 0 CHECK (home_points BETWEEN 0 AND 12),
    away_points integer NOT NULL DEFAULT 0 CHECK (away_points BETWEEN 0 AND 12),
    round_no integer NOT NULL DEFAULT 1 CHECK (round_no BETWEEN 1 AND 7),
    home_pick smallint NOT NULL DEFAULT 0 CHECK (home_pick BETWEEN 0 AND 3),
    away_pick smallint NOT NULL DEFAULT 0 CHECK (away_pick BETWEEN 0 AND 3),
    winner uuid,
    finished integer CHECK (finished>=0),
    crowd_minute integer CHECK (crowd_minute>=0),
    served boolean NOT NULL DEFAULT false,
    PRIMARY KEY(world,event_id),
    FOREIGN KEY(world,host) REFERENCES dhaka.characters(world,character_id),
    FOREIGN KEY(world,guest) REFERENCES dhaka.characters(world,character_id),
    CHECK (winner IS NULL OR (winner IN (host,guest) AND state IN ('score','forfeit'))),
    CHECK (state<>'forfeit' OR winner IS NOT NULL),
    CHECK (state<>'met' OR (host_arrived IS NOT NULL AND guest_arrived IS NOT NULL)),
    CHECK ((finished IS NULL) = (state IN ('invited','planned','live'))),
    CHECK (home_pick*away_pick=0 AND (state='live' OR home_pick+away_pick=0)),
    CHECK (NOT served OR crowd_minute IS NOT NULL)
);
CREATE UNIQUE INDEX ON dhaka.events(world,least(host,guest),greatest(host,guest),kind) WHERE finished IS NULL;
CREATE INDEX ON dhaka.events(world) WHERE finished IS NULL OR (crowd_minute IS NOT NULL AND NOT served);
CREATE INDEX ON dhaka.events(world,host,event_id DESC);
CREATE INDEX ON dhaka.events(world,guest,event_id DESC);

-- M10 and M12. One directed address book entry per pair and owner. Only a
-- mutual request permits mail. Phone numbers are scoped to the owner's book.
CREATE TABLE dhaka.contacts (
    number bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    world text NOT NULL,
    owner uuid NOT NULL,
    peer uuid NOT NULL CHECK (peer<>owner),
    wanted boolean NOT NULL DEFAULT false,
    muted boolean NOT NULL DEFAULT false,
    blocked boolean NOT NULL DEFAULT false,
    UNIQUE(world,owner,peer),
    FOREIGN KEY(world,owner) REFERENCES dhaka.characters(world,character_id),
    FOREIGN KEY(world,peer) REFERENCES dhaka.characters(world,character_id)
);
CREATE TABLE dhaka.messages (
    mail bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    world text NOT NULL,
    sender uuid NOT NULL,
    recipient uuid NOT NULL,
    body text NOT NULL CHECK (length(body) BETWEEN 1 AND 76),
    invitation boolean NOT NULL,
    sent timestamptz NOT NULL DEFAULT clock_timestamp(),
    opened timestamptz,
    cancelled boolean NOT NULL DEFAULT false,
    reply text CHECK (reply IS NULL OR (invitation AND opened IS NOT NULL AND reply IN ('accepted','declined'))),
    FOREIGN KEY(world,sender,recipient) REFERENCES dhaka.contacts(world,owner,peer),
    FOREIGN KEY(world,recipient,sender) REFERENCES dhaka.contacts(world,owner,peer),
    UNIQUE(world,mail,recipient,sender)
);
CREATE INDEX ON dhaka.messages(world,recipient,mail DESC);
CREATE INDEX ON dhaka.messages(world,sender,mail DESC);

-- Roles are granted outside the game. A report can cite one exact message
-- received by its author. The review interface cannot browse players' mail.
CREATE TABLE dhaka.moderators (
    world text NOT NULL,
    character_id uuid NOT NULL,
    role text NOT NULL CHECK (role IN ('reviewer','moderator','admin')),
    PRIMARY KEY(world,character_id),
    FOREIGN KEY(world,character_id) REFERENCES dhaka.characters(world,character_id)
);
CREATE TABLE dhaka.reports (
    report bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    world text NOT NULL,
    reporter uuid NOT NULL,
    subject uuid NOT NULL CHECK (subject<>reporter),
    mail bigint,
    reason text NOT NULL CHECK (length(reason) BETWEEN 1 AND 76),
    filed timestamptz NOT NULL DEFAULT clock_timestamp(),
    closed boolean NOT NULL DEFAULT false,
    UNIQUE(world,report,subject),
    UNIQUE(world,report),
    FOREIGN KEY(world,reporter) REFERENCES dhaka.characters(world,character_id),
    FOREIGN KEY(world,subject) REFERENCES dhaka.characters(world,character_id),
    FOREIGN KEY(world,mail,reporter,subject) REFERENCES dhaka.messages(world,mail,recipient,sender)
);
CREATE INDEX ON dhaka.reports(world,report DESC) WHERE NOT closed;
CREATE INDEX ON dhaka.reports(world,subject,report DESC);
CREATE TABLE dhaka.case_log (
    entry bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    world text NOT NULL,
    report bigint NOT NULL,
    actor uuid NOT NULL,
    operator_name text CHECK (operator_name IS NULL OR action='appeal'),
    action text NOT NULL CHECK (action IN
        ('review','silence','unsilence','remove','suspend','restore','close','appeal')),
    reason text NOT NULL CHECK (length(reason) BETWEEN 1 AND 76),
    recorded timestamptz NOT NULL DEFAULT clock_timestamp(),
    FOREIGN KEY(world,report) REFERENCES dhaka.reports(world,report),
    FOREIGN KEY(world,actor) REFERENCES dhaka.characters(world,character_id)
);
CREATE INDEX ON dhaka.case_log(world,report,entry DESC);
CREATE TABLE dhaka.sanctions (
    world text NOT NULL,
    subject uuid NOT NULL,
    action text NOT NULL CHECK (action IN ('silence','suspend')),
    report bigint NOT NULL,
    PRIMARY KEY(world,subject,action),
    FOREIGN KEY(world,report,subject) REFERENCES dhaka.reports(world,report,subject)
);
CREATE TABLE dhaka.role_log (
    recorded timestamptz NOT NULL DEFAULT clock_timestamp(),
    operator_name text NOT NULL DEFAULT current_user,
    world text NOT NULL,
    character_id uuid NOT NULL,
    role text NOT NULL CHECK (role IN ('reviewer','moderator','admin','none')),
    reason text NOT NULL CHECK (length(reason) BETWEEN 1 AND 76),
    FOREIGN KEY(world,character_id) REFERENCES dhaka.characters(world,character_id)
);

-- M14 meals. A bag breakfast consumes an existing item. A table order bills
-- and serves a participant once per dinner, without passing through their bag.
CREATE TABLE dhaka.consumption (
    meal bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    world text NOT NULL,
    character_id uuid NOT NULL,
    minute integer NOT NULL CHECK (minute>=0),
    item text NOT NULL,
    event_id bigint,
    receipt_id uuid UNIQUE REFERENCES dhaka.receipts(receipt_id),
    FOREIGN KEY(world,character_id) REFERENCES dhaka.characters(world,character_id),
    FOREIGN KEY(world,event_id) REFERENCES dhaka.events(world,event_id),
    CHECK ((event_id IS NULL)=(receipt_id IS NULL)),
    UNIQUE(world,event_id,character_id)
);
CREATE INDEX ON dhaka.consumption(character_id,meal DESC);
