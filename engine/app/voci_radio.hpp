#pragma once
// Le voci della radio (data/voci, da tools/voci/genera.py): parole e frasi già dette, messe in fila. Si legge il testo della striscia, in italiano, e si cerca il pezzo più lungo che
// il frasario conosce: in onda lo dice nella lingua del canale. Fuori dalla simulazione: niente che tocchi l'impronta. Quel che non si conosce si salta; se è troppo, resta il borbottio.

#include <array>
#include <cstdint>
#include <fstream>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace prizrak {

class VociRadio {
public:
    static constexpr int FREQUENZA = 22050, FILE_HZ = 11025;
    enum Lingua { en, de, ru, N_LINGUE };

    // Una volta per cartella. Una cartella che non c'è: nessuna voce, e la radio borbotta come prima
    static const VociRadio& di(const std::string& cartella_dati) {
        static std::map<std::string, std::unique_ptr<VociRadio>> caricate;
        auto& q = caricate[cartella_dati];
        if (!q) {
            q = std::make_unique<VociRadio>();
            for (const auto& [id, lingua] : std::array<std::pair<const char*, Lingua>, 8>{{{"en_joe", en}, {"en_norman", en}, {"en_john", en}, {"en_vctk", en}, {"de_thorsten", de}, {"de_mls", de}, {"ru_denis", ru}, {"ru_dmitri", ru}}})
                q->leggi(cartella_dati + "/voci/" + id + ".vox", lingua);
        }
        return *q;
    }
    bool presenti(Lingua l) const { return !voci_[l].empty(); }

    struct Pezzi {
        std::vector<std::string> chiavi;   // nell'ordine; "," è una pausa
        int conosciute = 0, sconosciute = 0;
        std::vector<std::string> ignote;
    };
    // Dal testo della striscia ai pezzi: le cifre una a una, la virgola fra due cifre si dice, le parole col frasario. Una voce qualsiasi basta: tutte conoscono le stesse chiavi per lingua
    Pezzi pezzi(const std::string& testo, Lingua l) const {
        Pezzi p;
        if (voci_[l].empty()) return p;
        const auto& voce = voci_[l].front();
        std::vector<std::string> parole;
        std::string cur;
        const auto chiudi = [&] {
            if (!cur.empty()) parole.push_back(cur), cur.clear();
        };
        for (std::size_t i = 0; i < testo.size(); ++i) {
            const char c = testo[i];
            if (c == ' ') chiudi();
            else if ((c == ',' || c == '.') && !(c == ',' && i > 0 && i + 1 < testo.size() && testo[i - 1] >= '0' && testo[i - 1] <= '9' && testo[i + 1] >= '0' && testo[i + 1] <= '9')) {
                chiudi();
                parole.emplace_back(",");
            } else cur += c;
        }
        chiudi();
        for (std::size_t i = 0; i < parole.size();) {
            if (parole[i] == ",") {
                p.chiavi.emplace_back(",");
                ++i;
                continue;
            }
            // il pezzo più lungo
            bool trovato = false;
            std::string pezzo;
            std::size_t quante = 0;
            std::string prova;
            for (std::size_t n = 1; n <= 9 && i + n <= parole.size(); ++n) {
                if (parole[i + n - 1] == ",") break;
                prova += (n > 1 ? " " : "") + parole[i + n - 1];
                if (voce.count(prova)) pezzo = prova, quante = n, trovato = true;
            }
            if (trovato) {
                p.chiavi.push_back(pezzo);
                ++p.conosciute;
                i += quante;
                continue;
            }
            // i numeri e le sigle che finiscono coi numeri: cifra per cifra
            const std::string& w = parole[i];
            std::string lettere;
            bool ha_cifre = false;
            for (const char c : w) ha_cifre = ha_cifre || (c >= '0' && c <= '9');
            if (ha_cifre) {
                for (const char c : w) {
                    if (c >= '0' && c <= '9') p.chiavi.emplace_back(1, c);
                    else if (c == ',') p.chiavi.emplace_back("VIRGOLA");
                }
                ++p.conosciute;
            } else {
                ++p.sconosciute;
                p.ignote.push_back(w);
            }
            ++i;
        }
        return p;
    }

    // Le parole in fila, a 22 050 Hz. scelta: chi parla; l'altezza fa di poche voci tante persone. Vuoto se ne manca troppa
    std::shared_ptr<const std::vector<float>> componi(const std::string& testo, Lingua l, std::uint64_t scelta) const {
        if (voci_[l].empty()) return nullptr;
        const Pezzi p = pezzi(testo, l);
        if (p.conosciute == 0 || p.sconosciute * 3 > p.conosciute) return nullptr;
        const auto& voce = voci_[l][scelta % voci_[l].size()];
        const double altezza = 0.94 + 0.12 * static_cast<double>((scelta * 37u) % 8u) / 7.0;
        auto fuori = std::make_shared<std::vector<float>>();
        const double passo = static_cast<double>(FILE_HZ) / FREQUENZA * altezza;
        for (const std::string& k : p.chiavi) {
            if (k == ",") {
                fuori->insert(fuori->end(), static_cast<std::size_t>(0.16 * FREQUENZA), 0.0f);
                continue;
            }
            const auto it = voce.find(k);
            if (it == voce.end()) continue;
            const auto& x = it->second;
            for (double u = 0.0; u + 1.0 < static_cast<double>(x.size()); u += passo) {
                const auto i = static_cast<std::size_t>(u);
                const double f = u - static_cast<double>(i);
                fuori->push_back(static_cast<float>((x[i] + (x[i + 1] - x[i]) * f) / 32768.0));
            }
            fuori->insert(fuori->end(), static_cast<std::size_t>(0.035 * FREQUENZA), 0.0f);
        }
        return fuori;
    }

private:
    using Voce = std::map<std::string, std::vector<std::int16_t>>;
    void leggi(const std::string& percorso, Lingua l) {
        std::ifstream f(percorso, std::ios::binary);
        if (!f) return;
        char testa[4];
        std::uint32_t hz = 0, n = 0;
        f.read(testa, 4);
        f.read(reinterpret_cast<char*>(&hz), 4);
        f.read(reinterpret_cast<char*>(&n), 4);
        if (!f || std::string(testa, 4) != "VOX1" || hz != FILE_HZ) return;
        Voce v;
        for (std::uint32_t i = 0; i < n; ++i) {
            std::uint16_t lk = 0;
            std::uint32_t ls = 0;
            f.read(reinterpret_cast<char*>(&lk), 2);
            std::string k(lk, '\0');
            f.read(k.data(), lk);
            f.read(reinterpret_cast<char*>(&ls), 4);
            std::vector<std::int16_t> x(ls);
            f.read(reinterpret_cast<char*>(x.data()), static_cast<std::streamsize>(ls) * 2);
            if (!f) return;
            v.emplace(std::move(k), std::move(x));
        }
        voci_[l].push_back(std::move(v));
    }
    std::array<std::vector<Voce>, N_LINGUE> voci_;
};

}  // namespace prizrak
