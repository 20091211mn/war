using System;
using System.Collections.Generic;
using System.Globalization;
using System.Net;
using System.Net.Sockets;
using System.Text;
using UnityEngine;

// اللعب عبر الشبكة المحلية (LAN) بـUDP: المضيف يشغّل المحاكاة كاملة (بوتات + إصابات) ويبثّ لقطة 20 مرة بالثانية؛ العميل يرسل موضعه وطلقاته.
// الاكتشاف: بثّ "WZ?" على المنفذ 47777 فيردّ المضيف بالاسم والخريطة. كل الرسائل نصية مفصولة بـ | وتُفصل الأسطر بـ \n.
public static class Net
{
    public enum Mode { Off, Host, Client }
    public static Mode mode = Mode.Off;
    public const int Port = 47777;
    public static string status = "", playerName = "Player";
    public class Found { public string ip, name; public int map, players; public float seen; }
    public static List<Found> found = new List<Found>();
    public static int myId = -1; public static bool joined, discovering;
    static UdpClient udp; static IPEndPoint hostEp;
    class Cl { public IPEndPoint ep; public int id; public Puppet pup; public float last; }
    static Dictionary<string, Cl> clients = new Dictionary<string, Cl>();
    static Dictionary<int, Puppet> puppets = new Dictionary<int, Puppet>();
    static int nextId = 1;
    static float nextSend, nextPose, nextDisc, lastRecv, nextJoin, joinStart;
    static List<string> events = new List<string>();
    public static int PlayerCount { get { return clients.Count + 1; } }

    static string F(float v) { return v.ToString("0.##", CultureInfo.InvariantCulture); }
    static float Pf(string s) { float r; float.TryParse(s, NumberStyles.Float, CultureInfo.InvariantCulture, out r); return r; }
    static int Pi(string s) { int r; int.TryParse(s, out r); return r; }
    static string Clean(string s) { if (string.IsNullOrEmpty(s)) return "Player"; var sb = new StringBuilder(); foreach (char c in s) if (char.IsLetterOrDigit(c) || c == '_' || c == '-') sb.Append(c); return sb.Length == 0 ? "Player" : sb.ToString(); }
    static void Send(IPEndPoint ep, string m)
    {
        if (udp == null || ep == null) return;
        try { var b = Encoding.UTF8.GetBytes(m); udp.Send(b, b.Length, ep); } catch (Exception e) { status = "net: " + e.Message; }
    }
    static void SendAll(string m) { foreach (var kv in clients) Send(kv.Value.ep, m); }

    public static string LocalIP()
    {
        try { using (var s = new Socket(AddressFamily.InterNetwork, SocketType.Dgram, ProtocolType.Udp)) { s.Connect("8.8.8.8", 65530); return ((IPEndPoint)s.LocalEndPoint).Address.ToString(); } } catch { }
        try { foreach (var a in Dns.GetHostEntry(Dns.GetHostName()).AddressList) if (a.AddressFamily == AddressFamily.InterNetwork) return a.ToString(); } catch { }
        return "?";
    }

    // ---------- بدء/إيقاف ----------
    public static bool StartHost()
    {
        Stop();
        try { udp = new UdpClient(Port); udp.EnableBroadcast = true; } catch (Exception e) { status = "Cannot host: " + e.Message; udp = null; return false; }
        mode = Mode.Host; clients.Clear(); nextId = 1; myId = 0; joined = true; status = "Hosting on " + LocalIP();
        return true;
    }
    public static void StartDiscovery()
    {
        if (mode != Mode.Off) return;
        if (udp == null) { try { udp = new UdpClient(0); udp.EnableBroadcast = true; } catch (Exception e) { status = "net: " + e.Message; udp = null; return; } }
        discovering = true; found.Clear(); nextDisc = 0f;
    }
    public static bool Join(string ip)
    {
        IPAddress a; if (!IPAddress.TryParse(ip.Trim(), out a)) { status = "Bad IP address"; return false; }
        if (udp == null) { try { udp = new UdpClient(0); udp.EnableBroadcast = true; } catch (Exception e) { status = "net: " + e.Message; udp = null; return false; } }
        discovering = false; hostEp = new IPEndPoint(a, Port); mode = Mode.Client; joined = false; myId = -1; joinStart = Time.unscaledTime; nextJoin = 0f; lastRecv = Time.unscaledTime; status = "Connecting...";
        return true;
    }
    public static void Stop()
    {
        try
        {
            if (mode == Mode.Client && joined) Send(hostEp, "Q|" + myId);
            if (mode == Mode.Host) SendAll("Z");
        }
        catch { }
        try { if (udp != null) udp.Close(); } catch { }
        udp = null; mode = Mode.Off; joined = false; discovering = false; myId = -1; clients.Clear(); puppets.Clear(); events.Clear(); hostEp = null;
    }

    // ---------- دورة التحديث (تُستدعى كل إطار) ----------
    public static void Tick()
    {
        if (udp == null) return;
        try
        {
            while (udp.Available > 0)
            {
                IPEndPoint ep = new IPEndPoint(IPAddress.Any, 0); var b = udp.Receive(ref ep);
                foreach (var line in Encoding.UTF8.GetString(b).Split('\n')) if (line.Length > 0) Handle(line, ep);
            }
        }
        catch (Exception e) { status = "net: " + e.Message; }
        if (udp == null) return;
        float t = Time.unscaledTime;
        if (mode == Mode.Host) HostTick(t); else if (mode == Mode.Client) ClientTick(t);
        else if (discovering)
        {
            if (t > nextDisc) { nextDisc = t + 1.5f; Discover(); }
            found.RemoveAll(f => t - f.seen > 6f);
        }
    }
    static void Discover()
    {
        var m = Encoding.UTF8.GetBytes("WZ?");
        try { udp.Send(m, m.Length, new IPEndPoint(IPAddress.Broadcast, Port)); } catch { }
        string ip = LocalIP(); int i = ip.LastIndexOf('.');
        if (i > 0) { try { udp.Send(m, m.Length, new IPEndPoint(IPAddress.Parse(ip.Substring(0, i) + ".255"), Port)); } catch { } }
    }

    static void Handle(string m, IPEndPoint ep)
    {
        var p = m.Split('|'); string c = p[0];
        if (c == "WZ?") { if (mode == Mode.Host && Game.I != null) Send(ep, "WZ!|" + Clean(playerName) + "|" + Game.I.MapIndex + "|" + PlayerCount); return; }
        if (c == "WZ!")
        {
            if (p.Length < 4) return; string ip = ep.Address.ToString(); Found f = null; foreach (var x in found) if (x.ip == ip) f = x;
            if (f == null) { f = new Found { ip = ip }; found.Add(f); }
            f.name = p[1]; f.map = Pi(p[2]); f.players = Pi(p[3]); f.seen = Time.unscaledTime; return;
        }
        if (mode == Mode.Host) HostHandle(c, p, ep); else if (mode == Mode.Client) ClientHandle(c, p, ep);
    }

    // ---------- المضيف ----------
    static void HostHandle(string c, string[] p, IPEndPoint ep)
    {
        string key = ep.ToString(); Cl cl; clients.TryGetValue(key, out cl);
        if (c == "J")
        {
            if (cl == null)
            {
                int team = Game.I.BalanceTeam(); int id = nextId++;
                var pup = Game.I.AddRemote(id, team, Clean(p.Length > 1 ? p[1] : "Player"));
                cl = new Cl { ep = ep, id = id, pup = pup, last = Time.unscaledTime }; clients[key] = cl;
                Game.I.Banner(pup.label + " joined");
            }
            Vector3 sp = cl.pup.tpos;
            Send(ep, "A|" + cl.id + "|" + cl.pup.team + "|" + Game.I.MapIndex + "|" + F(sp.x) + "|" + F(sp.y) + "|" + F(sp.z));
            return;
        }
        if (cl == null) return; cl.last = Time.unscaledTime;
        if (c == "P" && p.Length >= 8) { cl.pup.tpos = new Vector3(Pf(p[2]), Pf(p[3]), Pf(p[4])); cl.pup.tyaw = Pf(p[5]); cl.pup.wid = Pi(p[7]); cl.pup.lastSeen = Time.time; }
        else if (c == "S" && p.Length >= 9)
        {
            if (!cl.pup.Alive) return; int w = Mathf.Clamp(Pi(p[8]), 0, 2);
            Vector3 o = new Vector3(Pf(p[2]), Pf(p[3]), Pf(p[4])), d = new Vector3(Pf(p[5]), Pf(p[6]), Pf(p[7]));
            if (d.sqrMagnitude < 0.01f) return;
            Game.I.Shoot(cl.pup, o, d.normalized, Player.Ws[w].dmg, Player.Ws[w].range, w);
        }
        else if (c == "Q") { RemoveClient(key); }
    }
    static void RemoveClient(string key)
    {
        Cl cl; if (!clients.TryGetValue(key, out cl)) return;
        if (cl.pup != null) { Game.I.RemoveFighter(cl.pup); Game.I.Banner(cl.pup.label + " left"); }
        clients.Remove(key);
    }
    static void HostTick(float t)
    {
        List<string> dead = null;
        foreach (var kv in clients) if (t - kv.Value.last > 8f) { if (dead == null) dead = new List<string>(); dead.Add(kv.Key); }
        if (dead != null) foreach (var k in dead) RemoveClient(k);
        if (clients.Count == 0) { events.Clear(); return; }
        if (t < nextSend) return; nextSend = t + 0.05f;
        // اللقطة: كل مقاتل (لاعب/بوت/بعيد) بحقول مفصولة بفواصل، على دفعات من 9 لكل حزمة
        var sb = new StringBuilder(); int n = 0; string head = "W|" + Game.I.score[0] + "|" + Game.I.score[1] + "|";
        foreach (var f in Game.I.all)
        {
            if (f == null || f.netId < 0) continue;
            float yaw = f.transform.eulerAngles.y; int w = 0; var pl = f as Player; if (pl != null) { w = pl.cur; yaw = pl.Yaw; } else { var pu = f as Puppet; if (pu != null) w = pu.wid; }
            var pos = f.transform.position;
            sb.Append(f.netId).Append(',').Append(f.team).Append(',').Append(F(pos.x)).Append(',').Append(F(pos.y)).Append(',').Append(F(pos.z)).Append(',').Append(F(yaw)).Append(',').Append(Mathf.CeilToInt(f.hp)).Append(',').Append(w).Append(',').Append(f.kills).Append(',').Append(f.deaths).Append(',').Append(Clean(f.label)).Append(';');
            if (++n >= 9) { SendAll(head + sb); sb.Length = 0; n = 0; }
        }
        if (n > 0) SendAll(head + sb);
        if (events.Count > 0) { int i = 0; while (i < events.Count) { var eb = new StringBuilder(); int k = 0; while (i < events.Count && k < 12) { eb.Append(events[i]).Append('\n'); i++; k++; } SendAll(eb.ToString()); } events.Clear(); }
    }
    public static void AddShotEvent(int shooterId, int wid, Vector3 o, Vector3 end, bool hit)
    {
        if (mode != Mode.Host || clients.Count == 0 || events.Count > 120) return;
        events.Add("E|" + shooterId + "|" + wid + "|" + F(o.x) + "|" + F(o.y) + "|" + F(o.z) + "|" + F(end.x) + "|" + F(end.y) + "|" + F(end.z) + "|" + (hit ? 1 : 0));
    }
    public static void BroadcastFeed(string t) { if (mode == Mode.Host) SendAll("K|" + t); }
    public static void BroadcastMsg(string t) { if (mode == Mode.Host) SendAll("M|" + t); }
    public static void SendRespawn(Puppet p)
    {
        foreach (var kv in clients) if (kv.Value.pup == p) Send(kv.Value.ep, "R|" + F(p.tpos.x) + "|" + F(p.tpos.y) + "|" + F(p.tpos.z));
    }
    public static void SendHit(int shooterId)
    {
        foreach (var kv in clients) if (kv.Value.id == shooterId) Send(kv.Value.ep, "X");
    }

    // ---------- العميل ----------
    public static void SendShot(Vector3 o, Vector3 d, int wid)
    {
        if (mode != Mode.Client || !joined) return;
        Send(hostEp, "S|" + myId + "|" + F(o.x) + "|" + F(o.y) + "|" + F(o.z) + "|" + F(d.x) + "|" + F(d.y) + "|" + F(d.z) + "|" + wid);
    }
    static void ClientHandle(string c, string[] p, IPEndPoint ep)
    {
        lastRecv = Time.unscaledTime;
        if (c == "A" && p.Length >= 7)
        {
            if (joined) return; joined = true; myId = Pi(p[1]); status = "Connected";
            Game.I.OnJoined(Pi(p[3]), Pi(p[2]), new Vector3(Pf(p[4]), Pf(p[5]), Pf(p[6])), myId);
        }
        else if (!joined) return;
        else if (c == "W" && p.Length >= 4) ApplyRoster(p);
        else if (c == "E" && p.Length >= 10)
        {
            if (Pi(p[1]) == myId) return;
            Game.I.RemoteShotFx(Pi(p[2]), new Vector3(Pf(p[3]), Pf(p[4]), Pf(p[5])), new Vector3(Pf(p[6]), Pf(p[7]), Pf(p[8])), Pi(p[9]) == 1);
        }
        else if (c == "K" && p.Length >= 2) Game.I.Feed(p[1], true);
        else if (c == "M" && p.Length >= 2) Game.I.Banner(p[1]);
        else if (c == "R" && p.Length >= 4) Game.I.NetRespawn(new Vector3(Pf(p[1]), Pf(p[2]), Pf(p[3])));
        else if (c == "X") Game.I.HitConfirm();
        else if (c == "Z") { status = "Host closed the game"; Game.I.NetLost(status); }
    }
    static void ApplyRoster(string[] p)
    {
        Game.I.score[0] = Pi(p[1]); Game.I.score[1] = Pi(p[2]);
        foreach (var ent in p[3].Split(';'))
        {
            if (ent.Length == 0) continue; var f = ent.Split(','); if (f.Length < 11) continue;
            int id = Pi(f[0]), team = Pi(f[1]); Vector3 pos = new Vector3(Pf(f[2]), Pf(f[3]), Pf(f[4])); float yaw = Pf(f[5]), hp = Pf(f[6]); int w = Pi(f[7]), k = Pi(f[8]), d = Pi(f[9]);
            if (id == myId) { Game.I.SyncSelf(hp, k, d); continue; }
            Puppet pu; if (!puppets.TryGetValue(id, out pu) || pu == null) { pu = Game.I.MakePuppet(id, team, f[10], pos); puppets[id] = pu; }
            pu.SetNet(pos, yaw, hp, w, k, d, team);
        }
    }
    static void ClientTick(float t)
    {
        if (!joined)
        {
            if (t > nextJoin) { nextJoin = t + 1f; Send(hostEp, "J|" + Clean(playerName)); }
            if (t - joinStart > 8f) { status = "No answer from host"; Game.I.NetLost(status); }
            return;
        }
        if (t >= nextPose)
        {
            nextPose = t + 0.05f; var pl = Game.I.PlayerObj;
            if (pl != null) { var pos = pl.transform.position; Send(hostEp, "P|" + myId + "|" + F(pos.x) + "|" + F(pos.y) + "|" + F(pos.z) + "|" + F(pl.Yaw) + "|" + F(pl.Pitch) + "|" + pl.cur + "|" + (pl.aim ? 1 : 0)); }
        }
        // حذف كيانات اختفت من اللقطات
        List<int> gone = null; foreach (var kv in puppets) if (kv.Value == null || Time.time - kv.Value.lastSeen > 3f) { if (gone == null) gone = new List<int>(); gone.Add(kv.Key); }
        if (gone != null) foreach (var id in gone) { var pu = puppets[id]; puppets.Remove(id); if (pu != null) Game.I.RemoveFighter(pu); }
        if (t - lastRecv > 6f) { status = "Connection lost"; Game.I.NetLost(status); }
    }
}
