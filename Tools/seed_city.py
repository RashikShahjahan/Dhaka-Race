"""Bake stable household locations, age samples and street paths for Dhaka Life. Python 3.11+."""
from array import array
from collections import Counter, defaultdict
from heapq import heappush, heappop
from math import hypot, floor
from pathlib import Path
from random import Random
import hashlib
import itertools
import json
import struct
import sys

DATA = Path(__file__).resolve().parents[1] / "Unreal/Data/City"


def read(data, name):
    return json.loads((data / (name + ".json")).read_text(encoding="utf-8"))


def input_key(data):
    """Only spatial and population inputs affect the route sample. Labels are baked separately."""
    digest = hashlib.sha256(Path(__file__).read_bytes())
    with (data / "dhaka.bin").open("rb") as stream:
        stream.read(4)
        for i in range(3):
            size, = struct.unpack("<I", stream.read(4))
            payload = stream.read(size)
            if i:  # node and edge arrays, excluding the display names in the header
                digest.update(payload)
    for name in ("census", "density"):
        digest.update((data / (name + ".json")).read_bytes())
    districts = [(p["x"], p["z"]) for p in read(data, "places")["places"] if p["kind"] == "district"]
    venues = [(v["x"], v["z"], v["type"], v["category"]) for v in read(data, "venues")["venues"]]
    digest.update(json.dumps([districts, venues], separators=(",", ":")).encode())
    return digest.hexdigest()


def graph(data):
    with (data / "dhaka.bin").open("rb") as stream:
        assert stream.read(4) == b'DHK1'
        def block(kind):
            length, = struct.unpack("<I", stream.read(4))
            data = array(kind, stream.read(length))
            if sys.byteorder != "little":
                data.byteswap()
            return data
        block('B')
        points = block('f')
        nodes = list(zip(points[::2], points[1::2]))
        edges = block('i')
    adj = [[] for _ in nodes]
    residential = set()
    for a, b, flags in zip(edges[::3], edges[1::3], edges[2::3]):
        length = hypot(nodes[a][0]-nodes[b][0], nodes[a][1]-nodes[b][1])
        adj[a].append((b, length))
        adj[b].append((a, length))
        if not flags & 8 and flags & 7 < 3:
            residential.update((a,b))
    return nodes, adj, sorted(residential)


def shortest(nodes, adj, start, target):
    # A* on the two-way street graph. No off-network shortcuts across rivers.
    tx, tz = nodes[target]
    queue = [(0, 0, start)]
    costs, parent = {start: 0}, {}
    while queue:
        _, cost, node = heappop(queue)
        if node == target:
            path = [node]
            while node != start:
                node = parent[node]
                path.append(node)
            return path[::-1]
        if cost > costs[node]:
            continue
        for other, dist in adj[node]:
            new = cost+dist
            if new < costs.get(other, float("inf")):
                x, z = nodes[other]
                costs[other], parent[other] = new, node
                heappush(queue, (new+hypot(x-tx, z-tz), new, other))
    raise ValueError("Disconnected street graph")


def tile(point):
    return floor(point[0]/500), floor(point[1]/500)


class Index:
    def __init__(self):
        self.cells = defaultdict(list)

    def add(self, point, index):
        self.cells[tile(point)].append((point, index))

    def options(self, origin, radius):
        x, z = tile(origin)
        for r in range(radius, 70):
            pool = [item for i in range(x-r, x+r+1) for j in range(z-r,z+r+1)
                    for item in self.cells.get((i,j), ())]
            if pool:
                return pool
        raise ValueError("No destinations")


def allocate(total, weights):
    """Largest remainders with a minimum of one representative in each neighbourhood."""
    amounts = [1+(total-len(weights))*w/sum(weights) for w in weights]
    parts = [int(a) for a in amounts]
    for i in sorted(range(len(parts)), key=lambda i: parts[i]-amounts[i])[:total-sum(parts)]:
        parts[i] += 1
    return parts


def distance(p, q):
    return (p[0]-q[0])**2+(p[1]-q[1])**2


def housing_pools(nodes, housing, grid, anchors, districts):
    # Distribute a grid cell's mass among its residential road nodes. This
    # prevents road subdivision from multiplying the estimated population.
    def cell(pt):
        col = round((pt[0]-grid["x"])/grid["dx"])
        row = round((pt[1]-grid["z"])/grid["dz"])
        if 0 <= col < grid["width"] and 0 <= row < grid["height"]:
            return row*grid["width"]+col
    counts = Counter(cell(nodes[i]) for i in housing)
    coords = [(a["x"],a["z"]) for a in anchors]
    pools = [([],[]) for _ in anchors]
    for i in housing:
        pt = nodes[i]
        idx = cell(pt)
        if idx is None or not grid["peoplePerKm2"][idx]:
            continue
        area = min(range(len(coords)),key=lambda j: distance(pt,coords[j]))
        pools[area][0].append(i)
        pools[area][1].append(grid["peoplePerKm2"][idx]/counts[idx])
    groups = defaultdict(list)
    for i, place in enumerate(anchors):
        assert pools[i][0], place
        groups[districts[place["name"]]["thana"]].append(i)
    return pools, groups


def full_population(data=DATA):
    """Apportion each thana exactly once. The unmapped fringe uses grid area in km²."""
    census, grid = read(data, "census"), read(data, "density")
    anchors = [p for p in read(data, "places")["places"] if p["kind"] == "district"]
    districts = {d["name"]: d for d in census["districts"]}
    totals = {t["name"]: t["population"] for t in census["thanas"]}
    nodes, _, housing = graph(data)
    pools, groups = housing_pools(nodes, housing, grid, anchors, districts)
    if set(groups) - {""} != set(totals):
        raise ValueError("Each census thana needs a district")
    result = {}
    for thana, ids in groups.items():
        weights = [sum(pools[i][1]) for i in ids]
        count = totals[thana] if thana else round(sum(weights)*grid["dx"]*grid["dz"]/1e6)
        if count < len(ids):
            raise ValueError("Population smaller than district count")
        for i, size in zip(ids, allocate(count, weights)):
            result[anchors[i]["name"]] = (size, bool(thana))
    return result


def generate(data=DATA, output=DATA):
    rng = Random(202212)
    census, grid, venues = read(data, "census"), read(data, "density"), read(data, "venues")["venues"]
    regions = {r["id"]: r for r in census["regions"]}
    thanas = {r["name"]: r for r in census["thanas"]}
    districts = {d["name"]: d for d in census["districts"]}
    anchors = [p for p in read(data, "places")["places"] if p["kind"]=="district"]
    nodes, adj, housing = graph(data)
    roads = Index()
    for i, pt in enumerate(nodes):
        roads.add(pt, i)
    destinations = {k: Index() for k in ("work", "school", "college", "errand", "leisure")}
    for i, v in enumerate(venues):
        pt = (v["x"], v["z"])
        if v["category"] == "School":
            destinations["school"].add(pt, i)
        if v["category"] in ("College","University"):
            destinations["college"].add(pt, i)
        if v["type"] in ("store","tea","bank","market","books","hotel","gallery","salon") or v["category"] in ("Hospital","Civic office","School","Pharmacy"):
            destinations["work"].add(pt,i)
        if v["type"]=="market" or v["category"] in ("Groceries","Supermarket","Pharmacy","General store","Bakery"):
            destinations["errand"].add(pt,i)
        if v["type"] in ("tea","cinema","museum") or v["category"] in ("Library","Sports centre","Community hall"):
            destinations["leisure"].add(pt,i)

    pools, groups = housing_pools(nodes, housing, grid, anchors, districts)
    population = {}
    quotas = allocate(round(sum(t["population"] for t in thanas.values())/1000),
                      [t["population"] for t in thanas.values()])
    city_sample = dict(zip(thanas, quotas))
    for thana, ids in groups.items():
        weights = [sum(pools[i][1]) for i in ids]
        # Fringe agents are a separate sample. Never add surrounding upazila
        # or district totals to the two city corporations.
        size_hint = city_sample[thana] if thana else round(sum(weights)*grid["dx"]*grid["dz"]/1e9)
        for i, size in zip(ids, allocate(size_hint, weights)):
            population[i] = size

    paths = {}
    def trip(start, purpose):
        origin = nodes[start]
        radius = {"work":rng.choice([2,4,7,10]),"school":2,"college":4,"leisure":3,"errand":1}[purpose]
        options = destinations[purpose].options(origin, radius)
        for attempt in range(32):
            if attempt == 8:
                options = destinations[purpose].options(origin, radius+3)
            pt, venue = rng.choice(options)
            end = min(roads.options(pt,1),key=lambda o:distance(pt,o[0]))[1]
            if start!=end:
                break
        assert start != end
        key = start,end
        if key not in paths:
            paths[key] = shortest(nodes,adj,start,end)
        path = paths[key]
        return struct.pack("<HH",venue,len(path))+struct.pack(f"<{len(path)}I",*path)

    records = []
    family = 0
    for i, place in enumerate(anchors):
        area = districts[place["name"]]
        thana = thanas.get(area["thana"])
        ages = regions[area["region"]]["ages"]
        # Stratified age sampling uses the local under-10 share where known.
        weights = ages[:]
        if thana:
            weights[0] = sum(ages[1:])*thana["under10"]/(thana["male"]+thana["female"]-thana["under10"])
        # Do not force rare age bands into small neighbourhoods.
        cumulative = list(itertools.accumulate(weights))
        rng_fraction = rng.random()
        ages_here = [next(k for k,c in enumerate(cumulative) if c>(j+rng_fraction)*sum(weights)/population[i])*10+rng.randrange(10)
                     for j in range(population[i])]
        adults = [age for age in ages_here if age>=18]
        kids = [age for age in ages_here if age<18]
        rng.shuffle(adults)
        remaining = len(ages_here)
        while remaining:
            family += 1
            size = min(remaining,rng.randint(2,5))
            if remaining-size==1:
                size+=1
            home = rng.choices(*pools[i])[0]
            assert adults, "Every household needs an adult"
            household = [adults.pop()]
            for _ in range(size-len(household)):
                take_kid = kids and (len(adults)<(remaining-size)//2 or rng.random()<(len(kids)/(len(kids)+len(adults)))*1.5)
                household.append(kids.pop() if take_kid else adults.pop())
            for age in household:
                role = 1 if 5<=age<18 or (18<=age<=23 and rng.random()<.42) else 2 if 18<=age<66 and rng.random()<.77 else 0
                purpose = ("errand","school" if age<17 else "college","work")[role]
                extra = "leisure" if role==0 or rng.random()<.58 else "errand"
                records.append(struct.pack("<HBBBB",family,i,age,role,int(extra=="leisure"))+
                               trip(home,purpose)+trip(home,extra))
            remaining -= size
    result = struct.pack("<4sI",b"DAY1",len(records))+b"".join(records)
    (output / "routines.bin").write_bytes(result)
    (output / "routines.sha256").write_text(input_key(data) + " " + hashlib.sha256(result).hexdigest() + "\n")
    print(len(records),"sample residents,",family,"households,",len(paths),"distinct paths,",len(result),"bytes")


if __name__ == "__main__":
    generate()
