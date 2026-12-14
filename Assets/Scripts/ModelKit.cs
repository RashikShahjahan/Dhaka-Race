using System.Collections.Generic;
using System.IO;
using UnityEngine;

// Compact offline meshes from Tools/pack_models.py. Each entry holds
// either a normalized prop or a wardrobe part in Figure's millimetres.
public sealed class ModelKit
{
    public readonly Vector3[] points;
    public readonly Color32[] paint;
    public readonly int[] indices;
    static readonly Dictionary<string,ModelKit> library=new();

    ModelKit(BinaryReader input)
    {
        points=new Vector3[input.ReadInt32()];
        indices=new int[input.ReadInt32()];
        paint=new Color32[points.Length];
        for(int i=0;i<points.Length;i++)
            points[i]=new Vector3(input.ReadSingle(),input.ReadSingle(),input.ReadSingle());
        for(int i=0;i<paint.Length;i++)
            paint[i]=new Color32(input.ReadByte(),input.ReadByte(),input.ReadByte(),255);
        for(int i=0;i<indices.Length;i++) indices[i]=input.ReadUInt16();
    }

    public static ModelKit Get(string name)
    {
        if(library.Count==0)
        {
            using var file=File.OpenRead(Path.Combine(Application.streamingAssetsPath,"Dhaka","art.bin"));
            using var input=new BinaryReader(file);
            if(input.ReadUInt32()!=0x31545241) throw new InvalidDataException("Invalid model library");
            while(file.Position<file.Length) library.Add(input.ReadString(),new ModelKit(input));
        }
        return library[name];
    }

    public static Mesh Standalone(string name,float width,float height,float depth,float yaw=0)
    {
        var m=new Pottery();
        m.Model(name,0,0,0,width,height,depth,yaw);
        return m.BuildMesh(name);
    }
}
