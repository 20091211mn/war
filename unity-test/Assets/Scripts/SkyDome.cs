using UnityEngine;

// قبة سماء بألوان رؤوس (تدرّج أفق/سمت + سحب + وهج الشمس)، بدون أي مادة أو Shader خاص: تستعمل Sprites/Default (مضمّن دائماً)
public class SkyDome : MonoBehaviour
{
    public static SkyDome Create(Color horizon, Color zenith, float cloud)
    {
        var go = new GameObject("SkyDome"); var sd = go.AddComponent<SkyDome>();
        const int lat = 28, lon = 56; var v = new Vector3[(lat + 1) * (lon + 1)]; var c = new Color[v.Length]; var tr = new System.Collections.Generic.List<int>();
        Vector3 sun = -(Quaternion.Euler(38, -35, 0) * Vector3.forward);
        for (int i = 0; i <= lat; i++)
            for (int j = 0; j <= lon; j++)
            {
                float el = Mathf.Lerp(-0.12f, 1f, (float)i / lat) * (Mathf.PI / 2f), az = (float)j / lon * Mathf.PI * 2f;
                Vector3 d = new Vector3(Mathf.Cos(el) * Mathf.Cos(az), Mathf.Sin(el), Mathf.Cos(el) * Mathf.Sin(az));
                int k = i * (lon + 1) + j; v[k] = d * 330f;
                float h = Mathf.Clamp01(d.y); Color col = Color.Lerp(horizon, zenith, Mathf.Pow(h, 0.55f));
                float u = d.x / (d.y + 0.3f) * 1.1f + 20f, w = d.z / (d.y + 0.3f) * 1.1f + 20f;
                float n = Mathf.PerlinNoise(u, w) * 0.65f + Mathf.PerlinNoise(u * 2.3f + 7f, w * 2.3f + 3f) * 0.35f;
                float cl = Mathf.SmoothStep(0.5f, 0.78f, n) * Mathf.SmoothStep(0.03f, 0.3f, d.y) * cloud;
                col = Color.Lerp(col, new Color(0.98f, 0.98f, 1f), cl * 0.9f);
                float glow = Mathf.Pow(Mathf.Max(0f, Vector3.Dot(d, sun)), 48f); col = Color.Lerp(col, new Color(1f, 0.95f, 0.8f), Mathf.Clamp01(glow * 0.9f));
                c[k] = col;
            }
        for (int i = 0; i < lat; i++) for (int j = 0; j < lon; j++) { int a = i * (lon + 1) + j, b = a + 1, cc = a + lon + 1, dd = cc + 1; tr.Add(a); tr.Add(cc); tr.Add(b); tr.Add(b); tr.Add(cc); tr.Add(dd); }
        var m = new Mesh(); m.vertices = v; m.colors = c; m.SetTriangles(tr, 0); m.bounds = new Bounds(Vector3.zero, Vector3.one * 800f);
        go.AddComponent<MeshFilter>().sharedMesh = m;
        var mr = go.AddComponent<MeshRenderer>(); var sh = Shader.Find("Sprites/Default");
        if (sh != null) { var mat = new Material(sh); mat.renderQueue = 1000; mr.sharedMaterial = mat; }
        mr.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off; mr.receiveShadows = false;
        return sd;
    }
    void LateUpdate() { var c = Camera.main; if (c != null) transform.position = c.transform.position; }
}
