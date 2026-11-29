using UnityEngine;

// مجسّم جندي مفصّل من أجزاء (يُستعمل للبوتات واللاعبين عبر الشبكة): خوذة ونظارة وسترة حاملة وجيوب وحقيبة وقفازات وأحذية وبندقية
public static class SoldierModel
{
    static Transform P(Transform root, PrimitiveType pt, Vector3 pos, Vector3 scale, Color c, Vector3 rot = default(Vector3))
    {
        var p = GameObject.CreatePrimitive(pt); Object.Destroy(p.GetComponent<Collider>());
        p.transform.SetParent(root, false); p.transform.localPosition = pos; p.transform.localScale = scale; p.transform.localRotation = Quaternion.Euler(rot); Mat.Set(p, c); return p.transform;
    }
    public static void Build(Transform root, int team, out Transform legL, out Transform legR)
    {
        float v = Random.Range(-0.06f, 0.06f);
        Color uni = team == 0 ? new Color(0.52f + v, 0.17f, 0.14f) : new Color(0.15f, 0.27f + v, 0.52f);
        Color vest = new Color(uni.r * 0.5f, uni.g * 0.5f, uni.b * 0.5f), pants = new Color(0.2f + v * 0.5f, 0.22f, 0.18f), skin = new Color(0.82f, 0.64f, 0.5f);
        Color dark = new Color(0.09f, 0.09f, 0.11f), helmet = new Color(uni.r * 0.55f + 0.05f, uni.g * 0.55f + 0.05f, uni.b * 0.55f + 0.05f), glove = new Color(0.12f, 0.12f, 0.13f);
        // ساقان: محوّر عند الورك ليدور (الفخذ + الساق + الحذاء)
        legL = new GameObject("legL").transform; legL.SetParent(root, false); legL.localPosition = new Vector3(-0.13f, 0.86f, 0);
        legR = new GameObject("legR").transform; legR.SetParent(root, false); legR.localPosition = new Vector3(0.13f, 0.86f, 0);
        foreach (var lg in new[] { legL, legR })
        {
            P(lg, PrimitiveType.Cube, new Vector3(0, -0.4f, 0), new Vector3(0.2f, 0.8f, 0.24f), pants);
            P(lg, PrimitiveType.Cube, new Vector3(0, -0.8f, 0.05f), new Vector3(0.22f, 0.12f, 0.34f), dark);
        }
        P(root, PrimitiveType.Cube, new Vector3(0, 1.17f, 0), new Vector3(0.5f, 0.6f, 0.28f), uni);                                    // الجذع
        P(root, PrimitiveType.Cube, new Vector3(0, 1.22f, 0.02f), new Vector3(0.55f, 0.42f, 0.34f), vest);                              // سترة الحماية
        P(root, PrimitiveType.Cube, new Vector3(-0.14f, 1.08f, 0.2f), new Vector3(0.14f, 0.15f, 0.08f), dark);                          // جيب
        P(root, PrimitiveType.Cube, new Vector3(0.14f, 1.08f, 0.2f), new Vector3(0.14f, 0.15f, 0.08f), dark);
        P(root, PrimitiveType.Cube, new Vector3(0, 1.2f, -0.24f), new Vector3(0.4f, 0.5f, 0.2f), new Color(vest.r * 0.9f, vest.g * 0.9f, vest.b * 0.9f)); // حقيبة
        P(root, PrimitiveType.Sphere, new Vector3(0, 1.62f, 0), new Vector3(0.23f, 0.26f, 0.24f), skin);                                // الرأس
        P(root, PrimitiveType.Sphere, new Vector3(0, 1.68f, 0), new Vector3(0.3f, 0.22f, 0.32f), helmet);                               // الخوذة
        P(root, PrimitiveType.Cube, new Vector3(0, 1.64f, 0.12f), new Vector3(0.24f, 0.07f, 0.06f), dark);                              // نظارة
        P(root, PrimitiveType.Cube, new Vector3(-0.34f, 1.18f, 0.1f), new Vector3(0.13f, 0.5f, 0.14f), uni);                            // الذراع اليسرى
        P(root, PrimitiveType.Cube, new Vector3(0.3f, 1.2f, 0.22f), new Vector3(0.13f, 0.14f, 0.5f), uni);                              // الذراع اليمنى (ممسكة بالبندقية)
        P(root, PrimitiveType.Cube, new Vector3(0.3f, 1.2f, 0.5f), new Vector3(0.1f, 0.1f, 0.1f), glove);                               // قفاز
        P(root, PrimitiveType.Cube, new Vector3(0.14f, 1.2f, 0.52f), new Vector3(0.07f, 0.11f, 0.8f), dark);                            // البندقية
        P(root, PrimitiveType.Cube, new Vector3(0.14f, 1.1f, 0.44f), new Vector3(0.05f, 0.15f, 0.07f), dark);                           // مخزن
    }
    public static void Walk(Transform legL, Transform legR, float t, float amp, bool moving)
    {
        if (legL == null || legR == null) return;
        float a = moving ? Mathf.Sin(t) * amp : 0f;
        legL.localRotation = Quaternion.Euler(a, 0, 0); legR.localRotation = Quaternion.Euler(-a, 0, 0);
    }
}
