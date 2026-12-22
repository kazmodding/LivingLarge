// Heavy Weight: when each foot lands (0.42.1), inside namespace cfit. From the feet in the pose, only arithmetic, so that it can be tried outside the game.
// A foot that was lifted lands when it stops falling: in front, as it starts to go back under the body, or wherever it is down at its lowest again.
// Windows takes a moment to start a sound: once the stride is known the sound is asked for that much before the foot is down, once for each step.
struct Footfall {
    struct Foot { float y = 0, z = 0, low = 0, fall = 0; bool up = false, told = false; double at = -10; float every = 0; } f[2];  // every: from the other foot's landing to this one's
    double t = -10;
    int landed = 0;  // this update, really down: -1 left, 1 right (for the trial)
    // y: ahead, z: up, left and right, metres. lead: seconds before the landing. -> 0, -1 the left, 1 the right: sound now
    int step(double now, const float* y, const float* z, float lead) {
        landed = 0;
        const float dt = float(now - t);
        if (dt >= 0 && dt < 0.002f) return 0;  // (the same frame again)
        t = now;
        if (!(dt > 0 && dt < 0.2f)) { for (int i = 0; i < 2; ++i) f[i] = Foot{}, f[i].y = y[i], f[i].z = f[i].low = z[i]; return 0; }
        int out = 0;
        for (int i = 0; i < 2; ++i) {
            Foot& a = f[i];
            Foot& o = f[1 - i];
            const float vy = (y[i] - a.y) / dt, vz = (z[i] - a.z) / dt;
            a.y = y[i], a.z = z[i], a.low = std::min(z[i], a.up ? a.low : a.low + 0.02f * dt);
            if (!a.up) { if (z[i] > a.low + 0.045f && vz > 0) a.up = true, a.told = false, a.fall = 0; continue; }
            a.fall = std::max(a.fall, -vz);
            const float ahead = y[i] - y[1 - i];
            const bool stops = a.fall > 0.15f && vz > -(dt > 0.024f ? 0.4f : 0.2f) * a.fall;
            if (stops && ((ahead > 0.05f && vy < 0) || z[i] < a.low + 0.012f)) {
                a.up = false, a.low = z[i], landed = i ? 1 : -1;
                const float d = float(now - o.at);
                a.every = d > 0.16f && d < 1.1f ? (a.every > 0 && std::fabs(d - a.every) < 0.3f * a.every ? a.every + (d - a.every) * 0.5f : d) : 0.f;
                a.at = now;
                if (!a.told) out = landed;
                a.told = true;
            } else if (!a.told && lead > 0 && a.every > 0 && ahead > -0.05f && a.fall > 0 && now - o.at + dt * 0.5 >= a.every - lead)
                a.told = true, out = i ? 1 : -1;
        }
        return out;
    }
};
std::atomic<int> g_stepLead{60};         // milliseconds
std::atomic<int64_t> g_lands{0};         // (0.50.5) the same, but when the foot is really down: for the knock through the body
std::atomic<int64_t> g_strikes{0};       // the played character's: steps so far times two, and which foot the last one was (1: right)
