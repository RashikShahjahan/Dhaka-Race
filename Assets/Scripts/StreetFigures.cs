using System.Collections.Generic;
using UnityEngine;
using static UnityEngine.Mathf;

public sealed partial class Figure
{
    // Bake the stride once per outfit. Merge nearby vertices on the same
    // limb so the distant figures can share eight unrigged frames.
    public static Mesh[] StreetCycle(int style,bool cycling=false)
    {
        var f=new Figure(style);
        var cells=new Dictionary<(Vector3Int,int),int>();
        var rest=new List<Vector3>();
        var color=new List<Color32>();
        var dye=new List<Vector2>();
        var skin=new List<BoneWeight>();
        var remap=new int[f.v.Count];
        for(int i=0;i<f.v.Count;i++)
        {
            var w=f.weights[i];
            var key=(Vector3Int.RoundToInt(f.v[i]*(cycling?66:15)),w.boneIndex0);
            if(!cells.TryGetValue(key,out int index))
            {
                cells.Add(key,index=rest.Count);
                rest.Add(f.v[i]);
                skin.Add(w);
                color.Add(f.colors[i]);
                dye.Add(f.dyeSlots[i]);
            }
            remap[i]=index;
        }
        var faces=new List<int>();
        var unique=new HashSet<(int,int,int)>();
        for(int i=0;i<f.triangles.Count;i+=3)
        {
            int a=remap[f.triangles[i]],b=remap[f.triangles[i+1]],c=remap[f.triangles[i+2]];
            if(a==b || b==c || a==c) continue;
            if(!unique.Add((Min(a,Min(b,c)),Max(a,Max(b,c)),a+b+c))) continue;
            faces.Add(a); faces.Add(b); faces.Add(c);
        }
        var frames=new Mesh[8];
        var pose=new Matrix4x4[joints.Length];
        var angles=new float[pose.Length];
        var points=new Vector3[rest.Count];
        for(int frame=0;frame<frames.Length;frame++)
        {
            float t=frame*PI*.25f;
            angles[Spine]=cycling?-24:-4;
            angles[Head]=cycling?20:3;
            for(int i=0;i<2;i++)
            {
                int s=i==0?-1:1;
                if(cycling)
                {
                    // Two-link leg IK to a crank rotating under the saddle.
                    float down=.578f+.153f*s*Cos(t), ahead=.158f+.153f*s*Sin(t);
                    float bend=Acos(Clamp((down*down+ahead*ahead-.415f*.415f-.421f*.421f)/(2*.415f*.421f),-1,1));
                    angles[Thigh+i]=(Atan2(ahead,down)+bend*.5f)*Rad2Deg;
                    angles[Knee+i]=-bend*Rad2Deg;
                    angles[Arm+i]=55;
                    angles[Elbow+i]=44;
                }
                else
                {
                    angles[Knee+i]=-39*Max(0,s*Cos(t));
                    angles[Thigh+i]=24*s*Sin(t)-.5f*angles[Knee+i];
                    angles[Arm+i]=-20*s*Sin(t)-9;
                    angles[Elbow+i]=19;
                }
                angles[Foot+i]=-angles[Thigh+i]-angles[Knee+i];
            }
            for(int j=0;j<pose.Length;j++)
            {
                var p=joints[j]*.001f;
                var local=Matrix4x4.TRS(p,Quaternion.Euler(angles[j],0,0),Vector3.one)*Matrix4x4.Translate(-p);
                pose[j]=j==0?local:pose[parent[j]]*local;
            }
            for(int i=0;i<rest.Count;i++)
            {
                var w=skin[i];
                var p=rest[i];
                points[i]=pose[w.boneIndex0].MultiplyPoint3x4(p)*w.weight0+
                    pose[w.boneIndex1].MultiplyPoint3x4(p)*w.weight1+
                    pose[w.boneIndex2].MultiplyPoint3x4(p)*w.weight2+
                    pose[w.boneIndex3].MultiplyPoint3x4(p)*w.weight3;
            }
            var mesh=frames[frame]=new Mesh { name=cycling?"Rickshaw puller":"Distant pedestrian" };
            mesh.SetVertices(points);
            mesh.SetColors(color);
            mesh.SetUVs(0,rest);
            mesh.SetUVs(1,dye);
            mesh.SetTriangles(faces,0);
            mesh.RecalculateNormals();
            mesh.UploadMeshData(true);
        }
        return frames;
    }
}
