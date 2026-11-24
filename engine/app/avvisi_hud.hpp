#pragma once
// 0.85 (regola conflitto_085, D65): gli avvisi dell'HUD scritti apposta. Fino alla 0.84.3 la frase del registro di bordo andava sul vetro
// com'era, a capo da sé ogni sedici lettere: tre, quattro, cinque strisce strette da ricomporre a mente («UN CACCIA A / SINISTRA, A 300 /
// METRI»). Qui ogni frase che passa per la zona degli avvisi ha il suo testo corto, una o due righe di sedici lettere al più, scritto a mano
// in una tabella: il registro tiene la frase intera, il vetro dice l'essenziale. Solo disegno: niente di questo entra nello stato del volo

#include <cstddef>
#include <string>
#include <vector>

namespace prizrak {

inline constexpr std::size_t AVVISO_CORTO_LETTERE = 16, AVVISO_CORTO_RIGHE = 2;

struct AvvisoCorto {
    std::vector<std::string> righe;   // una o due, ognuna di sedici lettere al più; vuoto solo per una frase vuota
    bool ripiego = false;             // la tabella non conosce la frase: righe fatte con la regola di ripiego
};

// La frase del registro (o un avviso scritto dall'HUD) → le sue righe corte. La tabella va per schemi: il testo fisso della frase, con «*» al
// posto delle parti che cambiano (un nome d'arma, un numero, un nominativo), che tornano nelle righe corte accorciate quanto serve.
// Il ripiego, per una frase che la tabella non conosce: se sta in una riga resta com'è; se ha i due punti, la prima riga è quel che li precede
// e la seconda quel che li segue; se no si va a capo una volta fra due parole. Una riga che non ci sta finisce con «…». Mai più di due righe
AvvisoCorto avviso_corto_di(const std::string& riga);
std::vector<std::string> avviso_corto(const std::string& riga);

// Un nome dentro `lettere` lettere: via la parentesi, poi le ultime parole, e se non basta si tronca col punto («RADIOALTIM.»)
std::string accorcia_avviso(const std::string& s, std::size_t lettere);

// Le righe corte date da chi annota (0.84.3), tenute com'erano: solo strette alla zona, due righe di sedici lettere, se un nome le allunga
std::vector<std::string> stringi_avviso(const std::vector<std::string>& righe);

}  // namespace prizrak
