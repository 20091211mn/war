using UnityEngine;

// مقاتل شبكي: على المضيف يمثّل لاعباً بعيداً (الموضع من رسائل P)، وعند العميل يمثّل أي كيان آخر (من لقطات المضيف). يتحرك بالاستيفاء.
public class Puppet : Fighter
{
    Transform legL, legR; Renderer[] rs; Collider hitCol;
    public Vector3 tpos; public float tyaw, lastSeen; public int wid;
    float walkT, deathT = -10f, respawnAt; Vector3 lastPos; bool wasAlive = true;

    public void Init(int id, int t, string name)
    {
        netId = id; team = t; label = name;
        SoldierModel.Build(transform, t, out legL, out legR);
        var hb = new GameObject("PuppetBody"); hb.transform.SetParent(transform, false); hb.transform.localPosition = new Vector3(0, 0.95f, 0);
        var hit = hb.AddComponent<CapsuleCollider>(); hit.height = 1.95f; hit.radius = 0.42f; hb.AddComponent<HitProxy>().owner = this; hitCol = hit;
        rs = GetComponentsInChildren<Renderer>(); tpos = transform.position; lastPos = tpos; lastSeen = Time.time;
    }
    // عند العميل: تطبيق لقطة من المضيف
    public void SetNet(Vector3 pos, float yaw, float hpNow, int w, int k, int d, int team2)
    {
        tpos = pos; tyaw = yaw; wid = w; kills = k; deaths = d; team = team2; lastSeen = Time.time;
        bool aliveNow = hpNow > 0f; hp = hpNow;
        if (wasAlive && !aliveNow) deathT = Time.time;
        if (!wasAlive && aliveNow) { transform.position = pos; transform.rotation = Quaternion.Euler(0, yaw, 0); }
        wasAlive = aliveNow;
    }
    void Update()
    {
        bool a = Alive; bool vis = a || Time.time < deathT + 1.2f; foreach (var r in rs) r.enabled = vis;
        if (hitCol != null) hitCol.enabled = a;
        if (!a)
        {
            float fall = Mathf.Clamp01((Time.time - deathT) / 0.35f); transform.rotation = Quaternion.Euler(-88f * fall, transform.eulerAngles.y, 0f);
            if (Net.mode == Net.Mode.Host && Time.time > respawnAt)
            {
                hp = 100f; tpos = Game.I.SpawnPoint(team); transform.position = tpos; transform.rotation = Quaternion.identity; Net.SendRespawn(this);
            }
            return;
        }
        float dist = (tpos - transform.position).magnitude;
        if (dist > 6f) transform.position = tpos; else transform.position = Vector3.Lerp(transform.position, tpos, 1f - Mathf.Exp(-14f * Time.deltaTime));
        transform.rotation = Quaternion.Slerp(transform.rotation, Quaternion.Euler(0, tyaw, 0), 1f - Mathf.Exp(-14f * Time.deltaTime));
        Vector3 vel = (transform.position - lastPos) / Mathf.Max(Time.deltaTime, 0.001f); lastPos = transform.position; vel.y = 0;
        bool moving = vel.magnitude > 0.5f; if (moving) walkT += Time.deltaTime * 9f;
        SoldierModel.Walk(legL, legR, walkT, 32f, moving);
    }
    protected override void OnDeath() { deathT = Time.time; respawnAt = Time.time + 3f; }
}
