using UnityEngine;

// جسيم بسيط: سرعة + جاذبية، يتوقف عند الأرض ويختفي بعد life ثانية (حطام اصطدام، أظرف فارغة)
public class FxMove : MonoBehaviour
{
    public Vector3 vel; public float life = 0.7f, spin; float t;
    void Update()
    {
        t += Time.deltaTime; vel += Physics.gravity * Time.deltaTime; transform.position += vel * Time.deltaTime;
        if (spin != 0f) transform.Rotate(spin * Time.deltaTime, spin * 0.7f * Time.deltaTime, 0);
        if (transform.position.y < 0.03f) { var p = transform.position; p.y = 0.03f; transform.position = p; vel = Vector3.zero; spin = 0f; }
        if (t > life) Destroy(gameObject);
    }
}
