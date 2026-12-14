using UnityEngine;

// All distances are in world units. The orthographic camera has linear depth.
[RequireComponent(typeof(Camera))]
public sealed class Lens : MonoBehaviour
{
    public float focus=19;
    Camera view;
    Material finish;

    void Awake()
    {
        view=GetComponent<Camera>();
        view.depthTextureMode|=DepthTextureMode.Depth;
        finish=new Material(Resources.Load<Shader>("Lens"));
    }
    void OnDestroy() { Destroy(finish); }
    void OnRenderImage(RenderTexture source,RenderTexture target)
    {
        finish.SetVector("_Lens",new Vector4(focus,2*view.orthographicSize,0,0));
        Graphics.Blit(source,target,finish);
    }
}
