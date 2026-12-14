using System;
using System.Collections.Generic;
using System.IO;
using UnityEngine;

// Coordinates in the supplied street database are metres, with positive Z south.
public sealed class Dhaka
{
    [Serializable] public class Place
    {
        public string name, kind, style;
        public int x, z;
        public Vector2 Point => new Vector2(x, z);
        public string Pastime {
            get {
                if (name.Contains("Park") || name.Contains("Garden") || name.Contains("Lake") || name.Contains("Udyan")) return "Picnic";
                if (name.Contains("University") || name.Contains("Book") || name.Contains("Academy")) return "Book club";
                if (kind == "landmark") return "Sketching";
                return "Tea with friends";
            }
        }
    }
    [Serializable] public class Item { public string id, name, bn, unit, category, vendor; public int price; }
    [Serializable] class Places { public Place[] places; }
    [Serializable] class Goods { public Item[] items; }
    [Serializable] class Profile { public string name; public int[] xy, mci; }
    [Serializable] class Traffic { public int[] city; public Profile[] areas; }
    [Serializable] class Header { public string[] names; }

    public readonly Place[] places;
    public readonly Place home;
    public readonly Dictionary<string, Item> catalog = new Dictionary<string, Item>();
    readonly Traffic traffic;
    public Vector2[] Nodes { get; private set; }
    public int[] Edges { get; private set; }
    public string[] StreetNames { get; private set; }
    public Texture2D Terrain { get; private set; }
    // One continuous, linear data texture for the close terrain and the aerial view.
    // Red is land cover, green road class and blue the footprint of a building.
    const int Detail=4096;
    readonly Color32[] cover=new Color32[Detail*Detail];
    public int Index(Vector2 point)
    {
        var uv=UV(point);
        int x=Mathf.FloorToInt(uv.x*Detail), y=Mathf.FloorToInt(uv.y*Detail);
        return x>=0 && x<Detail && y>=0 && y<Detail?(Detail-1-y)*Detail+x:-1;
    }
    public int Pitch => Detail;
    public Color32 Land(int index) => (uint)index<cover.Length?cover[index]:default;
    public void MarkBuilding(int index,byte paint) { cover[index].b=paint; }
    public void UploadTerrain()
    {
        Terrain=new Texture2D(Detail,Detail,TextureFormat.RGBA32,true,true){wrapMode=TextureWrapMode.Clamp};
        Terrain.SetPixels32(cover);
        Terrain.Apply(true,true);
    }
    public byte Surface(Vector2 point)
    {
        return (byte)(Land(Index(point)).r/127);
    }
    public Vector2 World(Vector2 uv) => (uv-new Vector2(.46f,.435f))*32000;
    public Place District(Vector2 point)
    {
        float best=float.MaxValue;
        Place area=null;
        foreach(var p in places)
        {
            if(p.kind!="district") continue;
            float d=(point-p.Point).sqrMagnitude;
            if(d<best) { best=d; area=p; }
        }
        return area;
    }
    public int RoadCount { get; private set; }
    public int AreaCount { get; private set; }
    public string street { get; private set; }
    public static string FilePath(string file) => Path.Combine(Application.streamingAssetsPath, "Dhaka", file);
    public static T Read<T>(string file) => JsonUtility.FromJson<T>(File.ReadAllText(FilePath(file)));

    public Dhaka()
    {
        places = Read<Places>("places.json").places;
        home = Array.Find(places, p => p.name == "Sadarghat");
        foreach (Item item in Read<Goods>("catalog.json").items) catalog.Add(item.id, item);
        traffic = Read<Traffic>("congestion.json");
    }

    readonly Dictionary<Place,int> contacts = new Dictionary<Place,int>();
    public int Contact(Place place)
    {
        if(contacts.TryGetValue(place,out int known)) return known;
        int id=0;
        float best=float.MaxValue;
        for(int i=0;i<Neighbour.All.Length;i++)
        {
            var anchor=Array.Find(places,p=>p.name==Neighbour.All[i].area);
            float distance=(anchor.Point-place.Point).sqrMagnitude;
            if(distance<best) { best=distance;id=i; }
        }
        contacts.Add(place,id);
        return id;
    }

    readonly Dictionary<Place,int[]> corridors = new Dictionary<Place,int[]>();
    public float Congestion(Place place, int clock)
    {
        int slot = clock / 30 % 48 + (clock / 1440 % 7 >= 5 ? 48 : 0);
        if (!corridors.TryGetValue(place, out var local))
        {
            local = ClosestProfile(place);
            corridors.Add(place,local);
        }
        return (local[slot] + traffic.city[slot]) / 2000f;
    }

    int[] ClosestProfile(Place place)
    {
        float best = 1500 * 1500;
        int[] local = traffic.city;
        foreach (var route in traffic.areas)
            for (int i = 0; i < route.xy.Length; i += 2)
            {
                float d = (place.Point - new Vector2(route.xy[i], route.xy[i+1])).sqrMagnitude;
                if (d < best) { best = d; local = route.mci; }
            }
        return local;
    }

    public int Minutes(Place place, int clock)
    {
        float congestion = Congestion(place, clock);
        return 60 + Mathf.CeilToInt(Vector2.Distance(home.Point, place.Point) * .006f * congestion);
    }

    const int Size = 1024;
    public Vector2 UV(Vector2 p) => new Vector2(.46f + p.x / 32000, .435f + p.y / 32000);
    Vector2Int Pixel(Vector2 p) => Vector2Int.RoundToInt(UV(p) * Size);
    static byte[] Block(BinaryReader reader) => reader.ReadBytes(reader.ReadInt32());
    static void Plot(Color32[] map, int x, int y, Color32 color)
    {
        if (x >= 0 && x < Size && y >= 0 && y < Size) map[(Size - 1 - y) * Size + x] = color;
    }

    public Texture2D DrawMap()
    {
        using var file = new BinaryReader(File.OpenRead(FilePath("dhaka.bin")));
        if (file.ReadUInt32() != 0x314b4844) throw new InvalidDataException("Expected DHK1");
        var names = StreetNames = JsonUtility.FromJson<Header>(System.Text.Encoding.UTF8.GetString(Block(file))).names;
        var nodes = Nodes = new Vector2[file.ReadInt32() / 8];
        for (int i = 0; i < nodes.Length; i++) nodes[i] = new Vector2(file.ReadSingle(), file.ReadSingle());
        var edges = Edges = new int[file.ReadInt32() / 4];
        Buffer.BlockCopy(file.ReadBytes(edges.Length * 4), 0, edges, 0, edges.Length * 4);
        for (int i = 0; i < 5; i++) file.BaseStream.Seek(file.ReadInt32(), SeekOrigin.Current);
        var map = new Color32[Size * Size];
        Array.Fill(map, new Color32(213, 226, 205, 255));
        AreaCount = file.ReadInt32();
        List<float> hits = new List<float>();
        for (int poly = 0; poly < AreaCount; poly++)
        {
            bool water = file.ReadInt32() != 0;
            var ink = water ? new Color32(111, 190, 202, 255) : new Color32(132, 193, 140, 255);
            var points = new Vector2[file.ReadInt32() / 8];
            float low=Detail,high=0;
            for(int j=0;j<points.Length;j++)
            {
                var p=points[j]=UV(new Vector2(file.ReadSingle(),file.ReadSingle()))*Detail;
                low=Math.Min(low,p.y);
                high=Math.Max(high,p.y);
            }
            for(int y=Math.Max(0,(int)low);y<Math.Min(Detail,high);y++)
            {
                hits.Clear();
                var a=points[points.Length-1];
                float row=y+.5f;
                foreach(var b in points)
                {
                    if((a.y>row)!=(b.y>row)) hits.Add(a.x+(b.x-a.x)*(row-a.y)/(b.y-a.y));
                    a=b;
                }
                hits.Sort();
                for(int j=1;j<hits.Count;j+=2)
                {
                    int end=Math.Min(Detail,Mathf.CeilToInt(hits[j]-.5f));
                    for(int x=Math.Max(0,Mathf.CeilToInt(hits[j-1]-.5f));x<end;x++)
                    {
                        cover[(Detail-1-y)*Detail+x].r=water?(byte)254:(byte)127;
                        Plot(map,x*Size/Detail,y*Size/Detail,ink);
                    }
                }
            }
        }
        RoadCount = edges.Length / 3;
        float nearest = float.MaxValue;
        for (int e = 0; e < edges.Length; e += 3)
        {
            var start = nodes[edges[e]];
            var end = nodes[edges[e+1]];
            int flags = edges[e+2];
            string name = names[flags >> 8];
            float distance = ((start + end) * .5f - home.Point).sqrMagnitude;
            if (distance < nearest && name.Length > 0 && name[0] < 128) { nearest = distance; street = name; }
            var a = Pixel(start);
            var b = Pixel(end);
            bool major = (flags & 7) >= 3;
            Vector2 u=UV(start)*Detail,v=UV(end)*Detail;
            int steps=Math.Max(1,Mathf.CeilToInt((v-u).magnitude*1.3f));
            for(int j=0;j<=steps;j++)
            {
                var at=Vector2.Lerp(u,v,(float)j/steps);
                int x=(int)at.x,y=(int)at.y;
                if(x<1 || x>=Detail-1 || y<1 || y>=Detail-1) continue;
                int k=(Detail-1-y)*Detail+x;
                if(major)
                {
                    cover[k].g=cover[k-1].g=cover[k+1].g=cover[k-Detail].g=cover[k+Detail].g=255;
                }
                else if(cover[k].g==0) cover[k].g=120;
            }
            int count = Math.Max(1, Math.Max(Math.Abs(b.x - a.x), Math.Abs(b.y - a.y)));
            for (int i = 0; i <= count; i++)
            {
                int x = a.x + (b.x - a.x) * i / count, y = a.y + (b.y - a.y) * i / count;
                Plot(map, x, y, major ? new Color32(255, 204, 124, 255) : new Color32(255, 254, 239, 255));
                if (major) Plot(map, x+1, y, new Color32(255, 204, 124, 255));
            }
        }
        var tex = new Texture2D(Size, Size, TextureFormat.RGBA32, true);
        tex.SetPixels32(map);
        tex.Apply(true, true);
        return tex;
    }
}
