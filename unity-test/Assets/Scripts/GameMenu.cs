using UnityEngine;

// القائمة الرئيسية: عنوان كبير على اليسار فوق تدرّج داكن، ولوحة أنيقة على اليمين (الخريطة، البوتات، الرسوم، لعب فردي، LAN).
// شاشات: 0 رئيسية، 1 LAN، 2 اتصال.
public partial class Game
{
    int menuScreen; float menuFade; string ipText = "";
    Texture2D roundTex, gradTex; GUIStyle mTitle, mSub, mBtn, mLbl, mField, mSmall;
    int mfs;

    static Texture2D MakeRound(int size, int r)
    {
        var t = new Texture2D(size, size, TextureFormat.RGBA32, false); t.filterMode = FilterMode.Bilinear; t.wrapMode = TextureWrapMode.Clamp;
        for (int y = 0; y < size; y++) for (int x = 0; x < size; x++)
        {
            float dx = Mathf.Max(r - x - 0.5f, x + 0.5f - (size - r)), dy = Mathf.Max(r - y - 0.5f, y + 0.5f - (size - r));
            float d = (dx > 0 && dy > 0) ? Mathf.Sqrt(dx * dx + dy * dy) : Mathf.Max(dx, dy);
            t.SetPixel(x, y, new Color(1, 1, 1, Mathf.Clamp01(r - d + 0.5f)));
        }
        t.Apply(); return t;
    }
    void MenuInit(int u)
    {
        if (roundTex == null)
        {
            roundTex = MakeRound(48, 14);
            gradTex = new Texture2D(64, 1, TextureFormat.RGBA32, false); gradTex.wrapMode = TextureWrapMode.Clamp;
            for (int i = 0; i < 64; i++) gradTex.SetPixel(i, 0, new Color(0, 0, 0, Mathf.Pow(1f - i / 63f, 1.3f)));
            gradTex.Apply();
        }
        if (mfs == u && mBtn != null) return;
        mfs = u;
        mTitle = new GUIStyle(GUI.skin.label) { fontSize = Mathf.RoundToInt(u * 4.2f), fontStyle = FontStyle.Bold, alignment = TextAnchor.MiddleLeft }; mTitle.normal.textColor = Color.white;
        mSub = new GUIStyle(GUI.skin.label) { fontSize = Mathf.RoundToInt(u * 0.95f), alignment = TextAnchor.MiddleLeft }; mSub.normal.textColor = new Color(1, 1, 1, 0.85f);
        mLbl = new GUIStyle(GUI.skin.label) { fontSize = Mathf.RoundToInt(u * 0.8f), fontStyle = FontStyle.Bold, alignment = TextAnchor.MiddleLeft }; mLbl.normal.textColor = new Color(0.62f, 0.7f, 0.82f);
        mSmall = new GUIStyle(GUI.skin.label) { fontSize = Mathf.RoundToInt(u * 0.75f), alignment = TextAnchor.MiddleLeft, wordWrap = true }; mSmall.normal.textColor = new Color(1, 1, 1, 0.75f);
        mBtn = new GUIStyle(GUI.skin.button) { fontSize = Mathf.RoundToInt(u * 1.0f), fontStyle = FontStyle.Bold, alignment = TextAnchor.MiddleCenter };
        mBtn.border = new RectOffset(14, 14, 14, 14);
        mBtn.normal.background = roundTex; mBtn.hover.background = roundTex; mBtn.active.background = roundTex; mBtn.focused.background = roundTex;
        mBtn.normal.textColor = Color.white; mBtn.hover.textColor = Color.white; mBtn.active.textColor = Color.white; mBtn.focused.textColor = Color.white;
        mField = new GUIStyle(GUI.skin.textField) { fontSize = Mathf.RoundToInt(u * 1.0f), alignment = TextAnchor.MiddleCenter };
    }
    bool Btn(Rect r, string text, Color col)
    {
        var old = GUI.backgroundColor; bool hov = r.Contains(Event.current.mousePosition);
        GUI.backgroundColor = hov ? Color.Lerp(col, Color.white, 0.18f) : col;
        bool res = GUI.Button(r, text, mBtn); GUI.backgroundColor = old; return res;
    }
    // أزرار اختيار متجاورة (واحد محدد)؛ تعيد الفهرس المختار الجديد أو -1
    int Seg(Rect r, string[] labels, int sel)
    {
        float w = r.width / labels.Length; int res = -1;
        for (int i = 0; i < labels.Length; i++)
            if (Btn(new Rect(r.x + w * i + 2, r.y, w - 4, r.height), labels[i], i == sel ? new Color(0.16f, 0.5f, 0.9f) : new Color(0.2f, 0.23f, 0.3f))) res = i;
        return res;
    }

    void MenuGUI()
    {
        float W = Screen.width, H = Screen.height; var oldC = GUI.color;
        int u = Mathf.Max(16, Mathf.RoundToInt(H / 26f)); MenuInit(u);
        menuFade = Mathf.Min(1f, menuFade + Time.unscaledDeltaTime * 2.2f);
        GUI.color = new Color(1, 1, 1, menuFade);
        // تدرّج داكن على اليسار + خفوت أعلى/أسفل
        GUI.color = new Color(1, 1, 1, 0.92f * menuFade); GUI.DrawTexture(new Rect(0, 0, W * 0.72f, H), gradTex);
        GUI.color = new Color(0, 0, 0, 0.35f * menuFade); GUI.DrawTexture(new Rect(0, H - u * 3.2f, W, u * 3.2f), Texture2D.whiteTexture);
        GUI.color = new Color(1, 1, 1, menuFade);
        float lx = W * 0.06f, ty = H * 0.2f + (1f - menuFade) * u;
        GUI.Label(new Rect(lx, ty, W * 0.5f, u * 5.2f), "WARZONE", mTitle);
        GUI.color = new Color(0.9f, 0.2f, 0.2f, menuFade); GUI.DrawTexture(new Rect(lx + 4, ty + u * 5.1f, u * 5.2f, u * 0.28f), Texture2D.whiteTexture);
        GUI.color = new Color(0.22f, 0.45f, 0.95f, menuFade); GUI.DrawTexture(new Rect(lx + 4 + u * 5.4f, ty + u * 5.1f, u * 5.2f, u * 0.28f), Texture2D.whiteTexture);
        GUI.color = new Color(1, 1, 1, menuFade);
        GUI.Label(new Rect(lx, ty + u * 5.6f, W * 0.5f, u * 1.6f), "RED  vs  BLUE   -   TEAM SHOOTER", mSub);
        GUI.Label(new Rect(lx, ty + u * 7.4f, W * 0.45f, u * 3.4f), "4 maps   -   smart bots   -   LAN multiplayer\nWASD + mouse, or touch controls", mSmall);

        // لوحة اليمين
        float pw = Mathf.Min(W * 0.4f, u * 20f), px = W - pw - W * 0.04f, py = H * 0.12f, ph = H * 0.76f;
        GUI.color = new Color(0.05f, 0.06f, 0.09f, 0.82f * menuFade); GUI.DrawTexture(new Rect(px, py, pw, ph), Texture2D.whiteTexture, ScaleMode.StretchToFill, true, 0f, GUI.color, 0f, 18f);
        GUI.color = Color.white;
        float x = px + u * 1.1f, w = pw - u * 2.2f, y = py + u * 1.0f, bh = u * 2.2f, gap = u * 0.55f;

        if (menuScreen == 0)
        {
            GUI.Label(new Rect(x, y, w, u * 1.2f), "MAP", mLbl); y += u * 1.25f;
            if (Btn(new Rect(x, y, bh, bh), "<", new Color(0.2f, 0.23f, 0.3f))) { mapIdx = (mapIdx + MapNames.Length - 1) % MapNames.Length; PlayerPrefs.SetInt("map", mapIdx); BuildWorld(); }
            GUI.Label(new Rect(x + bh, y, w - bh * 2, bh), MapNames[mapIdx], new GUIStyle(mBtn) { normal = { background = null }, hover = { background = null }, active = { background = null } });
            if (Btn(new Rect(x + w - bh, y, bh, bh), ">", new Color(0.2f, 0.23f, 0.3f))) { mapIdx = (mapIdx + 1) % MapNames.Length; PlayerPrefs.SetInt("map", mapIdx); BuildWorld(); }
            y += bh + gap;
            GUI.Label(new Rect(x, y, w, u * 1.2f), "BOTS", mLbl); y += u * 1.25f;
            int bi = Seg(new Rect(x, y, w, bh), new[] { "6", "10", "16" }, System.Array.IndexOf(BotOpts, botCount));
            if (bi >= 0) { botCount = BotOpts[bi]; PlayerPrefs.SetInt("bots", botCount); }
            y += bh + gap;
            GUI.Label(new Rect(x, y, w, u * 1.2f), "GRAPHICS", mLbl); y += u * 1.25f;
            int gi = Seg(new Rect(x, y, w, bh), new[] { "SMOOTH", "HIGH" }, lowQ ? 0 : 1);
            if (gi >= 0) { lowQ = gi == 0; PlayerPrefs.SetInt("lowq", lowQ ? 1 : 0); ApplyQuality(); }
            y += bh + gap * 1.6f;
            if (Btn(new Rect(x, y, w, bh * 1.25f), "PLAY  (SOLO)", new Color(0.13f, 0.6f, 0.28f))) StartMatch();
            y += bh * 1.25f + gap;
            if (Btn(new Rect(x, y, w, bh), "LAN MULTIPLAYER", new Color(0.18f, 0.38f, 0.78f))) { menuScreen = 1; menuMsg = ""; Net.StartDiscovery(); ipText = lastIp; }
        }
        else if (menuScreen == 1)
        {
            GUI.Label(new Rect(x, y, w, u * 1.4f), "LAN MULTIPLAYER", new GUIStyle(mLbl) { fontSize = Mathf.RoundToInt(u * 1.1f) }); y += u * 1.5f;
            GUI.Label(new Rect(x, y, w, u * 1.2f), "Your IP:  " + Net.LocalIP() + "     Same Wi-Fi / hotspot required", mSmall); y += u * 1.6f;
            if (Btn(new Rect(x, y, w, bh * 1.15f), "HOST GAME  (" + MapNames[mapIdx] + ")", new Color(0.13f, 0.6f, 0.28f))) { StartHostMatch(); return; }
            y += bh * 1.15f + gap;
            GUI.Label(new Rect(x, y, w, u * 1.2f), "GAMES FOUND", mLbl); y += u * 1.25f;
            int shown = 0;
            foreach (var f in Net.found)
            {
                if (shown >= 3) break; shown++;
                if (Btn(new Rect(x, y, w, bh), f.name + "  -  " + (f.map >= 0 && f.map < MapNames.Length ? MapNames[f.map] : "?") + "  (" + f.players + ")", new Color(0.2f, 0.4f, 0.7f))) { lastIp = f.ip; if (Net.Join(f.ip)) menuScreen = 2; }
                y += bh + gap * 0.5f;
            }
            if (shown == 0) { GUI.Label(new Rect(x, y, w, bh), "Searching...", mSmall); y += bh; }
            y = Mathf.Max(y, py + ph - bh * 4.6f);
            GUI.Label(new Rect(x, y, w, u * 1.2f), "OR ENTER HOST IP", mLbl); y += u * 1.25f;
            ipText = GUI.TextField(new Rect(x, y, w * 0.58f, bh), ipText, 15, mField);
            if (Btn(new Rect(x + w * 0.6f, y, w * 0.4f, bh), "JOIN", new Color(0.18f, 0.38f, 0.78f))) { lastIp = ipText; if (Net.Join(ipText)) menuScreen = 2; else menuMsg = Net.status; }
            y += bh + gap;
            if (menuMsg != "") { GUI.Label(new Rect(x, y, w, u * 1.4f), menuMsg, new GUIStyle(mSmall) { normal = { textColor = new Color(1f, 0.55f, 0.45f) } }); }
            if (Btn(new Rect(x, py + ph - bh - u * 0.8f, w, bh), "BACK", new Color(0.3f, 0.32f, 0.38f))) { Net.Stop(); menuScreen = 0; menuMsg = ""; }
        }
        else
        {
            GUI.Label(new Rect(x, py + ph * 0.32f, w, u * 2f), "Connecting...", new GUIStyle(mLbl) { fontSize = Mathf.RoundToInt(u * 1.3f), alignment = TextAnchor.MiddleCenter });
            GUI.Label(new Rect(x, py + ph * 0.32f + u * 2.2f, w, u * 2f), Net.status, new GUIStyle(mSmall) { alignment = TextAnchor.MiddleCenter });
            if (Btn(new Rect(x, py + ph - bh - u * 0.8f, w, bh), "CANCEL", new Color(0.3f, 0.32f, 0.38f))) { Net.Stop(); menuScreen = 1; Net.StartDiscovery(); }
        }
        if (menuScreen == 0 && menuMsg != "") GUI.Label(new Rect(px, py + ph + u * 0.3f, pw, u * 1.4f), menuMsg, new GUIStyle(mSmall) { normal = { textColor = new Color(1f, 0.55f, 0.45f) } });
        GUI.color = new Color(1, 1, 1, 0.7f * menuFade);
        GUI.Label(new Rect(lx, H - u * 2.3f, W * 0.5f, u * 1.4f), "v" + Version, mSmall);
        if (updLink != "")
        {
            var r = new Rect(lx, H - u * 5.2f, Mathf.Min(W * 0.4f, u * 18f), u * 2.2f);
            if (Btn(r, updMsg + "  (tap)", new Color(0.1f, 0.5f, 0.2f))) Application.OpenURL(updLink);
        }
        GUI.color = oldC;
    }
}
