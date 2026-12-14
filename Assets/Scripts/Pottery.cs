using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Rendering;

// One vertex-coloured mesh per static set or moving joint.
public class Pottery
{
    readonly List<Vector3> vertices = new List<Vector3>();
    readonly List<Color32> colors = new List<Color32>();
    readonly List<int> indices = new List<int>();
    public static Color32 C(int rgb, byte a = 255) => new Color32((byte)(rgb >> 16), (byte)(rgb >> 8), (byte)rgb, a);
    // Anchor at the centre of the footprint and batch with the surrounding set.
    public void Model(string name,float x,float y,float z,float w,float h,float depth,float yaw=0)
    {
        var model=ModelKit.Get(name);
        var matrix=Matrix4x4.TRS(new Vector3(x,y,z),Quaternion.Euler(0,yaw,0),new Vector3(w,h,depth));
        int first=vertices.Count;
        foreach(var p in model.points) vertices.Add(matrix.MultiplyPoint3x4(p));
        colors.AddRange(model.paint);
        foreach(int i in model.indices) indices.Add(first+i);
    }

    public void Face(Vector3 a, Vector3 b, Vector3 c, Vector3 d, int color)
    {
        int i = vertices.Count;
        vertices.Add(a); vertices.Add(b); vertices.Add(c); vertices.Add(d);
        Color32 tint = C(color, (byte)((color >> 24) switch { 1=>0, 2=>245, 3=>226, 4=>216, 5=>201, _=>255 }));
        for (int j = 0; j < 4; j++) colors.Add(tint);
        indices.Add(i); indices.Add(i+1); indices.Add(i+2);
        indices.Add(i); indices.Add(i+2); indices.Add(i+3);
    }

    // A line from the pre-shaped Bangla lettering atlas. Its row is
    // encoded in the finish byte and each corner gets local UVs below.
    readonly List<int> labels=new();
    public void Sign(float x,float y,float z,float w,float h,int line,int color,bool reverse=false)
    {
        labels.Add(vertices.Count);
        Vector3 center=new(x,y,z), right=Vector3.right*(reverse?-w:w)*.5f, up=Vector3.up*h*.5f;
        Face(center-right-up,center-right+up,center+right+up,center+right-up,color);
        for(int i=vertices.Count-4;i<vertices.Count;i++) colors[i]=C(color,(byte)(10+line));
    }

    public void Box(float x,float y,float z,float w,float h,float depth,int color,float yaw = 0,float radius = .025f)
    {
        float r = Mathf.Min(radius, Mathf.Min(w,Mathf.Min(h,depth))*.45f);
        var rot = Quaternion.Euler(0,yaw,0);
        var center = new Vector3(x,y,z);
        Vector3 At(float u, float v, float t) => center + rot * new Vector3(u,v,t);
        w *= .5f; h *= .5f; depth *= .5f;
        for (int j = 0; j < 4; j++)
        {
            int sx = j < 2 ? 1 : -1, sz = j == 0 || j == 3 ? 1 : -1;
            var a = At(sx*(w-r), h, sz*(depth-r));
            var b = At(sx*w,h-r,sz*depth);
            var c = At(sx*w,r-h,sz*depth);
            var d = At(sx*(w-r),-h,sz*(depth-r));
            if (j % 2 == 0) sz *= -1; else sx *= -1;
            var e = At(sx*(w-r),h,sz*(depth-r));
            var f = At(sx*w,h-r,sz*depth);
            var g = At(sx*w,r-h,sz*depth);
            var k = At(sx*(w-r),-h,sz*(depth-r));
            Face(a,b,f,e,color);
            Face(b,c,g,f,color);
            Face(c,d,k,g,color);
        }
        w -= r; depth -= r;
        Face(At(w,h,depth),At(w,h,-depth),At(-w,h,-depth),At(-w,h,depth),color);
        Face(At(w,-h,depth),At(-w,-h,depth),At(-w,-h,-depth),At(w,-h,-depth),color);
    }

    public void Pot(float x,float y,float z,float bottom,float top,float height,int color,int n = 16)
    {
        var lo = new Vector3(x,y-height*.5f,z);
        var hi = lo + Vector3.up*height;
        var a = Vector3.forward;
        for (int j = 1; j <= n; j++)
        {
            float t = j*2*Mathf.PI/n;
            var b = new Vector3(Mathf.Sin(t),0,Mathf.Cos(t));
            Face(lo+a*bottom,lo+b*bottom,hi+b*top,hi+a*top,color);
            Face(hi,hi+a*top,hi+b*top,hi,color);
            Face(lo,lo+b*bottom,lo+a*bottom,lo,color);
            a = b;
        }
    }

    public void Oval(float x,float y,float z,float w,float h,float d,int color,float tilt=0,float yaw=0,int n=12)
    {
        var rot = Quaternion.Euler(0,yaw,tilt);
        var center = new Vector3(x,y,z);
        Vector3 Point(int i,int j)
        {
            float u = i*2*Mathf.PI/n, v = j*2*Mathf.PI/n - Mathf.PI/2;
            return center + rot * new Vector3(w*Mathf.Cos(v)*Mathf.Sin(u),h*Mathf.Sin(v),d*Mathf.Cos(v)*Mathf.Cos(u))*.5f;
        }
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n/2; j++)
                Face(Point(i,j),Point(i+1,j),Point(i+1,j+1),Point(i,j+1),color);
    }

    // Superellipsoids with smooth shared edges for upholstered furniture,
    // cushions and fruit. Exponent 1 gives a sphere, smaller values flatten it.
    public void Soft(float x,float y,float z,float w,float h,float d,int color,float exponent=.45f,float yaw=0,float roll=0)
    {
        const int n=32;
        int start=vertices.Count;
        var rotation=Quaternion.Euler(0,yaw,roll);
        float Curve(float a)=>Mathf.Sign(a)*Mathf.Pow(Mathf.Abs(a),exponent);
        for(int j=0;j<=n/2;j++)
        {
            float b=j*2*Mathf.PI/n-Mathf.PI/2;
            for(int i=0;i<n;i++)
            {
                float a=i*2*Mathf.PI/n;
                var local=new Vector3(w*Curve(Mathf.Sin(a))*Curve(Mathf.Cos(b)),h*Curve(Mathf.Sin(b)),
                    d*Curve(Mathf.Cos(a))*Curve(Mathf.Cos(b)));
                vertices.Add(new Vector3(x,y,z)+rotation*local*.5f);
                colors.Add(C(color,exponent<.8f?(byte)236:(byte)255));
                if(j==0) continue;
                int left=start+(j-1)*n+i,right=start+(j-1)*n+(i+1)%n;
                indices.Add(left); indices.Add(right); indices.Add(left+n);
                indices.Add(right); indices.Add(right+n); indices.Add(left+n);
            }
        }
    }

    // Bake untextured details into an imported facade in one draw. Mark
    // their UVs separately and preserve the artist's original normals.
    public void AppendTo(Mesh mesh)
    {
        if(vertices.Count==0) return;
        var original=mesh.normals;
        int count=mesh.vertexCount;
        vertices.InsertRange(0,mesh.vertices);
        colors.InsertRange(0,mesh.colors32);
        var uv=new List<Vector2>(mesh.uv);
        while(uv.Count<vertices.Count) uv.Add(new Vector2(-2,-2));
        for(int i=0;i<indices.Count;i++) indices[i]+=count;
        indices.InsertRange(0,mesh.triangles);
        mesh.SetVertices(vertices);
        mesh.SetColors(colors);
        mesh.SetUVs(0,uv);
        mesh.SetTriangles(indices,0);
        mesh.RecalculateNormals();
        var normals=mesh.normals;
        original.CopyTo(normals,0);
        mesh.normals=normals;
    }

    public Mesh BuildMesh(string name)
    {
        var mesh = new Mesh { name = name, indexFormat = IndexFormat.UInt32 };
        mesh.SetVertices(vertices);
        mesh.SetColors(colors);
        if(labels.Count>0)
        {
            var uv=new Vector2[vertices.Count];
            foreach(int i in labels)
            {
                uv[i+1]=Vector2.up;
                uv[i+2]=Vector2.one;
                uv[i+3]=Vector2.right;
            }
            mesh.uv=uv;
        }
        mesh.SetTriangles(indices,0);
        mesh.RecalculateNormals();
        mesh.UploadMeshData(true);
        return mesh;
    }

    public GameObject Bake(string name, Transform parent, Material material)
    {
        var mesh=BuildMesh(name);
        var go = new GameObject(name);
        go.transform.SetParent(parent,false);
        go.AddComponent<MeshFilter>().sharedMesh = mesh;
        go.AddComponent<MeshRenderer>().sharedMaterial = material;
        return go;
    }
}
