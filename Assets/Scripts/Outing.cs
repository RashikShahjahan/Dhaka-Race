using System;
using System.Collections.Generic;
using System.IO;
using UnityEngine;

// The supplied GLBs each contain one painted building or prop, followed by
// optional sign overlays. Read only the main tightly packed triangle mesh.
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
        var primary=file.meshes[0].primitives[0];
        var attributes=primary.attributes;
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
        var vertices=Vectors(attributes.POSITION);
        var normals=Vectors(attributes.NORMAL);
        var colors=new Color32[Seek(attributes.COLOR_0).count];
        for(int i=0;i<colors.Length;i++)
            colors[i]=new Color(reader.ReadSingle(),reader.ReadSingle(),reader.ReadSingle()).gamma;
        bool indexed=primary.indices!=0;
        var indices=indexed?Seek(primary.indices):null;
        var triangles=new int[indexed?indices.count:vertices.Length];
        for(int i=0;i<triangles.Length;i++)
            triangles[i]=!indexed?i:indices.componentType==5123?reader.ReadUInt16():reader.ReadInt32();
        Array.Reverse(triangles);
        var mesh=new Mesh {name=name, vertices=vertices,normals=normals,colors32=colors,triangles=triangles};
        if(painted && file.images!=null && file.images.Length>0)
        {
            var uv=new Vector2[Seek(attributes.TEXCOORD_0).count];
            for(int i=0;i<uv.Length;i++) uv[i]=new Vector2(reader.ReadSingle(),1-reader.ReadSingle());
            mesh.uv=uv;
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
            park.Oval(x,.26f,-3.99f,.94f,.72f,.87f,i%2==0?0x2f8957:0x63a54a,0,0,8);
            park.Oval(x,.58f,-4.12f,.24f,.24f,.21f,i%2==0?0xffcd3c:0xf26558,0,0,8);
        }
        grounds=park.Bake("Outing",null,material);
        guests=new[]{new Housemate(0,material),new Housemate(1,material)};
        locals=new[]{new Housemate(2,material),new Housemate(3,material)};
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
        for(int i=0;i<2;i++)
        {
            guests[i].root.gameObject.SetActive(i==who);
            locals[i].root.gameObject.SetActive(i==contact%2);
        }
        guests[who].Converse(-.91f,-1.78f,-59,time);
        locals[contact%2].Converse(.94f,-1.86f,54,time+2.1f);
    }
}
