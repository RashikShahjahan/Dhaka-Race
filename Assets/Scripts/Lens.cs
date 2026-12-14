using UnityEngine;

// The vertical span is measured at the subject in both projections.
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
        float slope=view.orthographic?0:Mathf.Tan(view.fieldOfView*Mathf.Deg2Rad*.5f);
        finish.SetVector("_Lens",new Vector4(focus,2*view.orthographicSize,slope,view.transform.forward.y));
        Graphics.Blit(source,target,finish);
    }
}
