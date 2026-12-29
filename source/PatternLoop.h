#pragma once

// Contador de tempo/indice. O resto do tempo passa para o passo seguinte,
// entao patterns rapidos nao perdem o sincronismo com FPS baixo.
struct PatternLoop {
    int index = 0;
    int time = 0;

    void Reset() { index = 0; time = 0; }

    template <class DurationFn>
    bool Update(int dt, int count, DurationFn duration, bool frozen)
    {
        if (count <= 0) return false;
        if (index >= count) index = 0;

        time += dt;
        bool changed = false;
        for (int guard = 0; guard < 256; guard++)
        {
            const int max = duration(index);
            if (max <= 0 || time < max) break;
            time -= max;
            if (!frozen)
            {
                index = (index + 1) % count;
                changed = true;
            }
        }
        return changed;
    }
};
