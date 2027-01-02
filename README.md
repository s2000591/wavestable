# Wavestable

Vektori- ja aaltotaulusyntikka, jossa **piste on jousen päässä**. Neljä aaltotaulua ruudun kulmissa, ja piste sekoittaa ne. Windows VST3 ja erillinen ohjelma. Tekijä Attic Workshop.

![Wavestable](docs/kuvat/wavestable.png)

> **0.1.0:** ensimmäinen versio. Testattu automaattisesti Linuxissa, ei vielä kokeiltu DAWissa eikä korvin.

## Käyttö

1. Valitse soundi tai paina **ARVO**: uusi soundi samasta ryhmästä. **PALAA** tuo edellisen takaisin.
2. **Raahaa pistettä** ruudussa. Kulmien taulut vaihtuvat valikosta, nuolista tai hiiren rullalla.
3. **Piirrä reitti** oikealla hiirennapilla. Jokainen nuotti kulkee sen omalla pallollaan, ja käden nopeusvaihtelu säilyy.
4. **EPÄVAKAUS** löysää jousta. Nollassa piste tottelee tarkasti, täysillä se heiluu, ajelehtii ja vetää virettä mukanaan.

| Säädin | Mitä tekee |
|---|---|
| **Syvyys** | Selaa kaikkien neljän taulun 16 kehystä yhtä aikaa. Modulaatiopyörä lisää sitä. |
| **Syv. liike** | Kuinka paljon liikeverho siirtää syvyyttä |
| **Karheus** | Vanhan digitaalisen syntikan portaat ja laskostuminen, tarkoituksella |
| **Leveys** | Epävireiset kaksoisäänet. 0 = täysin mono |
| **Reitin määrä** | Kutistaa reitin pistettä kohti |
| **Kierros** | Tahdissa 1/16–8 tahtia, tai vapaasti 80 ms – 32 s |

Efektit ovat omalla sivullaan: viisi paikkaa kirjaston efektimoduulista.

## Hyvä tietää

- Kahdeksan ääntä. Liikeverho ohjaa sekä suodinta että syvyyttä.
- Sama kappale soi alusta toistettuna joka kerta samalla tavalla, vaikka epävakaus olisi täysillä.
- Vapaalla kellolla (TAHTI pois) piirretty reitti kestää yhtä kauan kuin piirtäminen.
- Raskaimmat suotimet ovat MS-20, IR3109 ja Wasp. Kevyimmät ovat Muovi 24 dB ja Pois.
- Taulut, suotimet, reitit ja jaot ovat pysyvässä järjestyksessä. Uudet lisätään loppuun.

## Rakentaminen

```
git clone --recursive https://github.com/s2000591/wavestable
cmake -B build -A x64
cmake --build build --config Release
```

- `tests/MoottoriTest.cpp`: moottorin testit ja demot ilman JUCEa. `MoottoriTest tasot` mittaa soundien tasot tiedostoon `Source/Tasot.inc`
- `tests/PluginTest.cpp`: koko liitännäinen ja kuvakaappaukset (`-DWS_BUILD_TESTS=ON`)
- `Source/Taulut.h`: aaltotaulut ilman JUCEa

Suotimet, efektit ja kuusi ensimmäistä taulua tulevat [kirjastosta](https://github.com/s2000591/kirjasto). Fontit: IBM Plex Mono ja VT323 (SIL Open Font License, `Resources/`).
