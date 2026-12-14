using System;
using System.Collections.Generic;
using System.IO;
using UnityEngine;

// The supplied GLBs each contain one painted building or prop, followed by
// optional overlays. Street buildings share one atlas across all layers.
public static class DhakaModel
{
    [Serializable] class FileInfo { public Accessor[] accessors; public View[] bufferViews; public Part[] meshes; public Picture[] images; }
    [Serializable] class Accessor { public int bufferView, componentType, count; }
    [Serializable] class View { public int byteOffset, byteLength; }
    [Serializable] class Picture { public int bufferView; }
    [Serializable] class Part { public Primitive[] primitives; }
    [Serializable] class Primitive { public int indices; public Attributes attributes; }
    [Serializable] class Attributes { public int POSITION, NORMAL, COLOR_0, TEXCOORD_0; }

    public static Mesh Load(string name, Material painted=null)
    {
        string path=Path.Combine(Application.streamingAssetsPath,"Dhaka","Models",name+".glb");
        using var reader=new BinaryReader(File.OpenRead(path));
        if (reader.ReadUInt32()!=0x46546c67 || reader.ReadUInt32()!=2) throw new InvalidDataException(name);
        reader.ReadUInt32();
        int length=reader.ReadInt32();
        reader.ReadUInt32();
        var file=JsonUtility.FromJson<FileInfo>(System.Text.Encoding.UTF8.GetString(reader.ReadBytes(length)));
        long start=reader.BaseStream.Position+8;
        Accessor Seek(int id)
        {
            var a=file.accessors[id];
            reader.BaseStream.Position=start+file.bufferViews[a.bufferView].byteOffset;
            return a;
        }
        Vector3[] Vectors(int id)
        {
            var a=Seek(id);
            if(a.componentType!=5126) throw new InvalidDataException(name);
            var data=new Vector3[a.count];
            for(int i=0;i<data.Length;i++) data[i]=new Vector3(reader.ReadSingle(),reader.ReadSingle(),-reader.ReadSingle());
            return data;
        }
        bool textured=painted && file.images!=null && file.images.Length>0;
        // Landmark signs have separate node transforms and materials. Only
        // the street kit has its overlays in the same space as the facade.
        bool building=textured && name.Contains("_");
        var vertices=new List<Vector3>();
        var normals=new List<Vector3>();
        var colors=new List<Color32>();
        var uv=new List<Vector2>();
        var triangles=new List<int>();
        for(int layer=0;layer<(building?file.meshes.Length:1);layer++)
        {
            var part=file.meshes[layer].primitives[0];
            var a=part.attributes;
            int first=vertices.Count;
            var positions=Vectors(a.POSITION);
            vertices.AddRange(positions);
            normals.AddRange(Vectors(a.NORMAL));
            int count=Seek(a.COLOR_0).count;
            for(int i=0;i<count;i++)
                colors.Add(new Color(reader.ReadSingle(),reader.ReadSingle(),reader.ReadSingle()).gamma);
            if(textured)
            {
                count=Seek(a.TEXCOORD_0).count;
                for(int i=0;i<count;i++) uv.Add(new Vector2(reader.ReadSingle(),1-reader.ReadSingle()));
            }
            var index=part.indices==0?null:Seek(part.indices);
            int startIndex=triangles.Count;
            count=index?.count??positions.Length;
            for(int i=0;i<count;i++)
                triangles.Add(first+(index==null?i:index.componentType==5123?reader.ReadUInt16():reader.ReadInt32()));
            // The little leaves on balcony plants are double sided.
            if(layer==2) triangles.AddRange(triangles.GetRange(startIndex,count));
            triangles.Reverse(startIndex,count);
            if(name=="stall")
            {
                for(int i=triangles.Count-3;i>=startIndex;i-=3)
                {
                    bool Fruit(int j) => vertices[triangles[j]].y is >1.08f and <1.46f;
                    if(Fruit(i) && Fruit(i+1) && Fruit(i+2)) triangles.RemoveRange(i,3);
                }
            }
        }
        var mesh=new Mesh {name=name};
        mesh.SetVertices(vertices);
        mesh.SetNormals(normals);
        mesh.SetColors(colors);
        mesh.SetTriangles(triangles,0);
        if(name=="stall") StreetFront.Produce(mesh);
        if(textured)
        {
            mesh.SetUVs(0,uv);
            if(building) StreetFront.Finish(mesh);
            var image=file.bufferViews[file.images[0].bufferView];
            reader.BaseStream.Position=start+image.byteOffset;
            var atlas=new Texture2D(2,2,TextureFormat.RGBA32,true){name=name,anisoLevel=4};
            if(!atlas.LoadImage(reader.ReadBytes(image.byteLength),true)) throw new InvalidDataException(name);
            painted.mainTexture=atlas;
            painted.EnableKeyword("PAINTED");
        }
        mesh.RecalculateBounds();
        mesh.UploadMeshData(true);
        return mesh;
    }
}

public class Outing
{
    readonly Dictionary<string,Mesh> models=new Dictionary<string,Mesh>();
    readonly Material clay;
    readonly GameObject grounds;
    readonly List<GameObject> scenery=new List<GameObject>();
    readonly Housemate[] guests;
    readonly Housemate[] locals;
    public Dhaka.Place location { get; private set; }
    float time;

    public Outing(Material material)
    {
        clay=material;
        var park=new Pottery();
        park.Box(0,-.43f,0,13,.83f,9.6f,0x845d42);
        park.Box(0,-.088f,0,13.14f,.19f,9.78f,0x8bba56);
        for(int i=0;i<13;i++) for(int j=0;j<3;j++)
            park.Box(i-6,.02f,-2.3f+j,.98f,.06f,.975f,(i+j)%2==0?0xe7b381:0xeabc8b);
        for(int i=0;i<19;i++)
        {
            if (i>6 && i<12) continue;
            float x=-5.9f+i*.655f;
            park.Model("plant-bushdetailed",x,.015f,-3.99f,1,.535f,.89f,i*59);
            park.Model(i%2==0?"flower-redb":"flower-yellowa",x,.365f,-4.15f,.365f,.433f,.356f,i*33);
        }
        grounds=park.Bake("Outing",null,material);
        guests=new[]{new Housemate(0,material),new Housemate(1,material)};
        // Each named contact keeps the same appearance on return visits.
        int[] styles={2,3,4,21,10,11,26,5,18,27};
        locals=new Housemate[Neighbour.All.Length];
        for(int i=0;i<locals.Length;i++)
        {
            locals[i]=new Housemate(styles[i],material);
            if(i>=2) locals[i].SizeFor(20000+i,30);
        }
        foreach(var actor in guests) actor.root.SetParent(grounds.transform);
        foreach(var actor in locals) actor.root.SetParent(grounds.transform);
        grounds.SetActive(false);
    }

    void Model(string name,float x,float z,float scale,float yaw=0)
    {
        if(!models.TryGetValue(name,out var mesh)) models[name]=mesh=DhakaModel.Load(name);
        var go=new GameObject(name);
        go.transform.SetParent(grounds.transform);
        go.AddComponent<MeshFilter>().sharedMesh=mesh;
        go.AddComponent<MeshRenderer>().sharedMaterial=clay;
        go.transform.localScale=Vector3.one*scale;
        go.transform.rotation=Quaternion.Euler(0,yaw,0);
        go.transform.position=new Vector3(x,.04f,z)-go.transform.rotation*(new Vector3(mesh.bounds.center.x,mesh.bounds.min.y,mesh.bounds.center.z)*scale);
        scenery.Add(go);
    }

    public void Show(Dhaka.Place place, int who, int contact, float dt)
    {
        grounds.SetActive(place!=null);
        if(place==null) return;
        if(place!=location)
        {
            location=place;
            foreach(var previous in scenery) UnityEngine.Object.Destroy(previous);
            scenery.Clear();
            if(place.kind=="landmark")
            {
                if(!models.ContainsKey(place.style)) models[place.style]=DhakaModel.Load(place.style);
                var size=models[place.style].bounds.size;
                Model(place.style,0,2.21f,Mathf.Min(10/size.x,4.9f/size.z,5/size.y));
            }
            else
            {
                string style=string.IsNullOrEmpty(place.style)?"old":place.style;
                for(int i=-1;i<=1;i++)
                {
                    if(place.Pastime=="Picnic") Model("palm",i*3.55f,2.8f,.35f,60*i);
                    else Model((i==0?style:i==1?"suburb":"old")+"_0",i*3.58f,2.5f,.175f);
                }
            }
            Model("stall",-4.42f,-1.7f,.62f,12);
            Model("palm",-5.57f,1.91f,.41f);
            Model("palm",5.49f,.88f,.4f,36);
        }
        time+=dt;
        for(int i=0;i<guests.Length;i++) guests[i].root.gameObject.SetActive(i==who);
        for(int i=0;i<locals.Length;i++) locals[i].root.gameObject.SetActive(i==contact);
        guests[who].Converse(-.91f,-1.78f,-59,time,false);
        locals[contact].Converse(.94f,-1.86f,54,time,true);
    }
}
